/*
 * SPDX-License-Identifier: BSD-3-Clause
 * SPDX-FileCopyrightText: 2026 Antonio Vázquez Blanco
 */

#include "nl80211.h"

#include <errno.h>
#include <net/if.h>
#include <stdlib.h>
#include <string.h>

#include <linux/nl80211.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/genl.h>
#include <netlink/netlink.h>

/** @brief How many times a dump interrupted by a wiphy change is tried. */
#define DUMP_ATTEMPTS 3

/** @brief What the dump callback collects. */
struct dump_state {
    struct wlnk_nl80211_wiphy *list; /**< Wiphys found so far. */
    size_t n;                        /**< Number of wiphys in the list. */
    size_t cap;                      /**< Allocated length of the list. */
    int err;         /**< First failure in a callback, as a negative errno. */
    int interrupted; /**< The kernel marked the dump as inconsistent. */
};

/** @brief Turns a negative libnl error code into a negative errno. */
static int _errno_from_nl(int nlerr)
{
    switch (nlerr) {
    case -NLE_NOMEM:
        return -ENOMEM;
    case -NLE_PERM:
        return -EPERM;
    case -NLE_NOACCESS:
        return -EACCES;
    case -NLE_AF_NOSUPPORT:
        return -EAFNOSUPPORT;
    case -NLE_OBJ_NOTFOUND:
        return -ENOENT;
    default:
        return -EIO;
    }
}

static int _find_index(const struct dump_state *st, uint32_t index)
{
    for (size_t i = 0; i < st->n; i++)
        if (st->list[i].index == index)
            return 1;
    return 0;
}

static int _append(struct dump_state *st, uint32_t index,
                   const struct nlattr *name_attr)
{
    const char *name = nla_data(name_attr);
    int len = nla_len(name_attr);
    char *copy;

    /* The name must be a non-empty, NUL-terminated string */
    if (len < 2 || !memchr(name, '\0', (size_t)len) || name[0] == '\0')
        return -EPROTO;

    if (st->n == st->cap) {
        size_t cap = st->cap ? st->cap * 2 : 4;
        struct wlnk_nl80211_wiphy *list =
            realloc(st->list, cap * sizeof(*list));

        if (!list)
            return -ENOMEM;
        st->list = list;
        st->cap = cap;
    }

    copy = strdup(name);
    if (!copy)
        return -ENOMEM;

    st->list[st->n].index = index;
    st->list[st->n].name = copy;
    st->n++;
    return 0;
}

static int _on_wiphy(struct nl_msg *msg, void *arg)
{
    struct dump_state *st = arg;
    struct nlattr *tb[NL80211_ATTR_MAX + 1];
    uint32_t index;

    /* libnl-tiny doesn't report this flag, so look for it here */
    if (nlmsg_hdr(msg)->nlmsg_flags & NLM_F_DUMP_INTR)
        st->interrupted = 1;

    if (genlmsg_parse(nlmsg_hdr(msg), 0, tb, NL80211_ATTR_MAX, NULL) < 0 ||
        !tb[NL80211_ATTR_WIPHY] || !tb[NL80211_ATTR_WIPHY_NAME] ||
        nla_len(tb[NL80211_ATTR_WIPHY]) < (int)sizeof(uint32_t)) {
        st->err = -EPROTO;
        return NL_STOP;
    }
    index = nla_get_u32(tb[NL80211_ATTR_WIPHY]);

    /* A split dump sends several messages per wiphy: keep the first */
    if (_find_index(st, index))
        return NL_OK;

    st->err = _append(st, index, tb[NL80211_ATTR_WIPHY_NAME]);
    return st->err == 0 ? NL_OK : NL_STOP;
}

/** @brief Keeps the errno from an error the kernel sends back. */
static int _on_error(struct sockaddr_nl *nla, struct nlmsgerr *nlerr, void *arg)
{
    struct dump_state *st = arg;

    (void)nla;
    st->err = nlerr->error < 0 ? nlerr->error : -EIO;
    return NL_STOP;
}

static int _compare_index(const void *a, const void *b)
{
    const struct wlnk_nl80211_wiphy *wa = a;
    const struct wlnk_nl80211_wiphy *wb = b;

    return (wa->index > wb->index) - (wa->index < wb->index);
}

/**
 * @brief Opens an nl80211 socket whose callbacks fill @p st.
 *
 * @param sock Set to the socket on success. Free it with nl_socket_free().
 * @param family Set to the nl80211 family id on success.
 * @return 0 or a negative errno.
 */
static int _open(struct nl_sock **sock, int *family, struct dump_state *st)
{
    struct nl_sock *s;
    struct nl_cb *cb;
    int ret;

    s = nl_socket_alloc();
    if (!s)
        return -ENOMEM;
    ret = genl_connect(s);
    if (ret < 0)
        goto fail;

    ret = genl_ctrl_resolve(s, "nl80211");
    if (ret < 0)
        goto fail;
    *family = ret;

    ret = nl_socket_modify_cb(s, NL_CB_VALID, NL_CB_CUSTOM, _on_wiphy, st);
    if (ret < 0)
        goto fail;
    /* libnl-tiny has no nl_socket_modify_err_cb() */
    cb = nl_socket_get_cb(s);
    if (!cb) {
        ret = -NLE_NOMEM;
        goto fail;
    }
    ret = nl_cb_err(cb, NL_CB_CUSTOM, _on_error, st);
    nl_cb_put(cb);
    if (ret < 0)
        goto fail;

    *sock = s;
    return 0;

fail:
    nl_socket_free(s);
    return _errno_from_nl(ret);
}

/**
 * @brief Runs one wiphy dump on a connected socket.
 *
 * @return 0, a negative errno, or 1 if the dump was interrupted by a wiphy
 *         change and should be tried again.
 */
static int _dump_once(struct nl_sock *sock, int family, struct dump_state *st)
{
    struct nl_msg *msg;
    int ret;

    msg = nlmsg_alloc();
    if (!msg)
        return -ENOMEM;
    if (!genlmsg_put(msg, NL_AUTO_PID, NL_AUTO_SEQ, family, 0, NLM_F_DUMP,
                     NL80211_CMD_GET_WIPHY, 0) ||
        nla_put_flag(msg, NL80211_ATTR_SPLIT_WIPHY_DUMP) < 0) {
        nlmsg_free(msg);
        return -ENOMEM;
    }
    ret = nl_send_auto_complete(sock, msg);
    nlmsg_free(msg);
    if (ret < 0)
        return _errno_from_nl(ret);

    ret = nl_recvmsgs_default(sock);
    if (st->err != 0)
        return st->err;
    if (st->interrupted || ret == -NLE_DUMP_INTR)
        return 1;
    if (ret < 0)
        return _errno_from_nl(ret);
    return 0;
}

int wlnk_nl80211_wiphy_list(struct wlnk_nl80211_wiphy **out, size_t *n)
{
    struct dump_state st = {0};
    struct nl_sock *sock;
    int family;
    int ret;

    if (!out || !n)
        return -EINVAL;
    *out = NULL;
    *n = 0;

    ret = _open(&sock, &family, &st);
    if (ret < 0)
        return ret;

    for (int attempt = 0; attempt < DUMP_ATTEMPTS; attempt++) {
        wlnk_nl80211_wiphy_list_free(&st.list, st.n);
        st.n = 0;
        st.cap = 0;
        st.err = 0;
        st.interrupted = 0;

        ret = _dump_once(sock, family, &st);
        if (ret != 1)
            break;
    }
    if (ret == 1)
        ret = -EAGAIN;
    if (ret < 0)
        goto out;

    if (st.n > 1)
        qsort(st.list, st.n, sizeof(*st.list), _compare_index);
    *out = st.list;
    *n = st.n;
    st.list = NULL;
    st.n = 0;

out:
    wlnk_nl80211_wiphy_list_free(&st.list, st.n);
    nl_socket_free(sock);
    return ret;
}

void wlnk_nl80211_wiphy_list_free(struct wlnk_nl80211_wiphy **list, size_t n)
{
    if (!list || !*list)
        return;
    for (size_t i = 0; i < n; i++)
        free((*list)[i].name);
    free(*list);
    *list = NULL;
}

/**
 * @brief Gets the one wiphy that an nl80211 attribute selects.
 *
 * @param attr NL80211_ATTR_WIPHY or NL80211_ATTR_IFINDEX.
 * @param value The wiphy index or the ifindex.
 * @param out Set to the wiphy on success; left alone on failure.
 * @return 0 or a negative errno.
 */
static int _get(int attr, uint32_t value, struct wlnk_nl80211_wiphy **out)
{
    struct dump_state st = {0};
    struct nl_sock *sock;
    struct nl_msg *msg;
    int family;
    int ret;

    ret = _open(&sock, &family, &st);
    if (ret < 0)
        return ret;
    /* The reply or an error is all we read: no ACK after it */
    nl_socket_disable_auto_ack(sock);

    msg = nlmsg_alloc();
    if (!msg) {
        ret = -ENOMEM;
        goto out;
    }
    if (!genlmsg_put(msg, NL_AUTO_PID, NL_AUTO_SEQ, family, 0, 0,
                     NL80211_CMD_GET_WIPHY, 0) ||
        nla_put_u32(msg, attr, value) < 0) {
        nlmsg_free(msg);
        ret = -ENOMEM;
        goto out;
    }
    ret = nl_send_auto_complete(sock, msg);
    nlmsg_free(msg);
    if (ret < 0) {
        ret = _errno_from_nl(ret);
        goto out;
    }

    ret = nl_recvmsgs_default(sock);
    if (st.err != 0)
        ret = st.err;
    else if (ret < 0)
        ret = _errno_from_nl(ret);
    else if (st.n != 1)
        ret = -EPROTO;
    else
        ret = 0;
    if (ret < 0)
        goto out;

    *out = st.list;
    st.list = NULL;
    st.n = 0;

out:
    wlnk_nl80211_wiphy_list_free(&st.list, st.n);
    nl_socket_free(sock);
    return ret;
}

int wlnk_nl80211_wiphy_get(uint32_t index, struct wlnk_nl80211_wiphy **out)
{
    int ret;

    if (!out)
        return -EINVAL;
    *out = NULL;

    ret = _get(NL80211_ATTR_WIPHY, index, out);
    if (ret == 0 && (*out)->index != index) {
        wlnk_nl80211_wiphy_free(out);
        ret = -EPROTO;
    }
    return ret;
}

int wlnk_nl80211_wiphy_get_by_ifname(const char *ifname,
                                     struct wlnk_nl80211_wiphy **out)
{
    unsigned int ifindex;
    int ret;

    if (!ifname || !out)
        return -EINVAL;
    *out = NULL;

    ifindex = if_nametoindex(ifname);
    if (ifindex == 0) {
        if (errno == ENODEV || errno == ENXIO)
            return -ENODEV;
        return errno > 0 ? -errno : -EIO;
    }

    ret = _get(NL80211_ATTR_IFINDEX, ifindex, out);
    /* The request is well formed, so the kernel's -EINVAL means the
     * interface has no wiphy: it is not a Wi-Fi interface */
    return ret == -EINVAL ? -ENODEV : ret;
}

void wlnk_nl80211_wiphy_free(struct wlnk_nl80211_wiphy **wiphy)
{
    wlnk_nl80211_wiphy_list_free(wiphy, 1);
}
