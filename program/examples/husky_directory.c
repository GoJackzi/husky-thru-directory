/* husky-directory - on-chain wallet profile directory for Thru Betanet.
 * Anyone registers one profile (display name / X handle / GitHub username)
 * keyed by their fee-payer pubkey in a single index account; registering
 * again updates their own record. Based on the official Thru C SDK
 * counter quickstart pattern (thru.org/docs), like husky-guestbook.
 */
#include <stddef.h>
#include <thru-sdk/c/tn_sdk.h>
#include <thru-sdk/c/tn_sdk_syscall.h>
#include "husky_directory.h"

static int valid_name(uchar const *s, uint len) {
    if (len < 1 || len > HUSKY_DIR_MAX_NAME_LEN) return 0;
    for (uint i = 0; i < len; i++) if (s[i] < 0x20 || s[i] > 0x7e) return 0;
    return 1;
}
static int valid_x(uchar const *s, uint len) {
    if (len > HUSKY_DIR_MAX_X_LEN) return 0;
    for (uint i = 0; i < len; i++) {
        uchar c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '_')) return 0;
    }
    return 1;
}
static int valid_github(uchar const *s, uint len) {
    if (len > HUSKY_DIR_MAX_GITHUB_LEN) return 0;
    if (len > 0 && (s[0] == '-' || s[len - 1] == '-')) return 0;
    for (uint i = 0; i < len; i++) {
        uchar c = s[i];
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
              (c >= '0' && c <= '9') || c == '-')) return 0;
    }
    return 1;
}

static void handle_create_index(uchar const *instruction_data) {
    husky_dir_create_args_t const *args =
        (husky_dir_create_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    uchar const *proof_data = args->proof_size > 0
        ? instruction_data + sizeof(husky_dir_create_args_t) : NULL;
    if (tsys_account_create(account_idx, args->index_program_seed,
                            proof_data, args->proof_size) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_CREATE_FAILED);
    if (tsys_set_account_data_writable(account_idx) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    if (tsys_account_resize(account_idx, sizeof(husky_dir_index_t)) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_RESIZE_FAILED);
    void *data = tsdk_get_account_data_ptr(account_idx);
    if (data == NULL) tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    husky_dir_index_t *index = (husky_dir_index_t *)data;
    memset(index, 0, sizeof(husky_dir_index_t));
    index->account_type = HUSKY_DIR_ACCOUNT_TYPE_INDEX_V1;
    index->profile_count = 0UL;
    memcpy(&index->creator_pubkey,
           tsdk_txn_get_acct_addrs(tsdk_get_txn()), sizeof(tn_pubkey_t));
    tsdk_return(TSDK_SUCCESS);
}

static void handle_register(uchar const *instruction_data) {
    husky_dir_register_args_t const *args =
        (husky_dir_register_args_t const *)instruction_data;
    ushort account_idx = args->account_index;
    uchar const *name = instruction_data + sizeof(husky_dir_register_args_t);
    uchar const *x = name + args->name_len;
    uchar const *github = x + args->x_len;
    if (!valid_name(name, args->name_len) || !valid_x(x, args->x_len) ||
        !valid_github(github, args->github_len))
        tsdk_revert(HUSKY_DIR_ERR_INVALID_PROFILE_FIELD);
    void *data = tsdk_get_account_data_ptr(account_idx);
    if (data == NULL) tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_DATA_ACCESS_FAILED);
    tsdk_account_meta_t const *meta = tsdk_get_account_meta(account_idx);
    if (!tsdk_is_account_owned_by_current_program(account_idx) ||
        meta->data_sz != sizeof(husky_dir_index_t) ||
        ((uchar const *)data)[0] != HUSKY_DIR_ACCOUNT_TYPE_INDEX_V1)
        tsdk_revert(HUSKY_DIR_ERR_INVALID_INDEX_ACCOUNT);
    if (tsys_set_account_data_writable(account_idx) != TSDK_SUCCESS)
        tsdk_revert(HUSKY_DIR_ERR_ACCOUNT_SET_WRITABLE_FAILED);
    husky_dir_index_t *index = (husky_dir_index_t *)data;
    tn_pubkey_t const *owner = tsdk_txn_get_acct_addrs(tsdk_get_txn());
    husky_dir_profile_t *slot = NULL;
    for (ulong i = 0; i < index->profile_count && i < HUSKY_DIR_MAX_PROFILES; i++) {
        if (memcmp(&index->profiles[i].owner_pubkey, owner, sizeof(tn_pubkey_t)) == 0) {
            slot = &index->profiles[i];
            break;
        }
    }
    if (slot == NULL) {
        if (index->profile_count >= HUSKY_DIR_MAX_PROFILES)
            tsdk_revert(HUSKY_DIR_ERR_DIRECTORY_FULL);
        slot = &index->profiles[index->profile_count];
        index->profile_count++;
    }
    memset(slot, 0, sizeof(husky_dir_profile_t));
    memcpy(&slot->owner_pubkey, owner, sizeof(tn_pubkey_t));
    slot->name_len = args->name_len;
    memcpy(slot->name, name, args->name_len);
    slot->x_len = args->x_len;
    if (args->x_len > 0) memcpy(slot->x_handle, x, args->x_len);
    slot->github_len = args->github_len;
    if (args->github_len > 0) memcpy(slot->github, github, args->github_len);
    tsys_emit_event((uchar const *)&index->profile_count, sizeof(ulong));
    tsdk_return(TSDK_SUCCESS);
}

TSDK_ENTRYPOINT_FN void start(void) {
    tsdk_txn_t const *txn = tsdk_get_txn();
    uchar const *instruction_data = tsdk_txn_get_instr_data(txn);
    ulong sz = tsdk_txn_get_instr_data_sz(txn);
    if (sz < sizeof(uint)) tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE);
    switch (*(uint const *)instruction_data) {
        case HUSKY_DIR_INSTRUCTION_CREATE_INDEX: {
            if (sz < sizeof(husky_dir_create_args_t))
                tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            husky_dir_create_args_t const *a =
                (husky_dir_create_args_t const *)instruction_data;
            if (sz != sizeof(husky_dir_create_args_t) + a->proof_size)
                tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            handle_create_index(instruction_data);
            break;
        }
        case HUSKY_DIR_INSTRUCTION_REGISTER: {
            if (sz < sizeof(husky_dir_register_args_t))
                tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            husky_dir_register_args_t const *a =
                (husky_dir_register_args_t const *)instruction_data;
            if (sz != sizeof(husky_dir_register_args_t) + a->name_len +
                      a->x_len + a->github_len)
                tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE);
            handle_register(instruction_data);
            break;
        }
        default:
            tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_TYPE);
    }
    tsdk_revert(HUSKY_DIR_ERR_INVALID_INSTRUCTION_TYPE);
}
