#ifndef HUSKY_DIRECTORY_H
#define HUSKY_DIRECTORY_H
#include <thru-sdk/c/tn_sdk.h>

#define HUSKY_DIR_ERR_INVALID_INSTRUCTION_DATA_SIZE (0x2100UL)
#define HUSKY_DIR_ERR_INVALID_INSTRUCTION_TYPE      (0x2101UL)
#define HUSKY_DIR_ERR_ACCOUNT_CREATE_FAILED         (0x2102UL)
#define HUSKY_DIR_ERR_ACCOUNT_SET_WRITABLE_FAILED   (0x2103UL)
#define HUSKY_DIR_ERR_ACCOUNT_RESIZE_FAILED         (0x2104UL)
#define HUSKY_DIR_ERR_ACCOUNT_DATA_ACCESS_FAILED    (0x2105UL)
#define HUSKY_DIR_ERR_INVALID_INDEX_ACCOUNT         (0x2106UL)
#define HUSKY_DIR_ERR_INVALID_PROFILE_FIELD         (0x2107UL)
#define HUSKY_DIR_ERR_DIRECTORY_FULL                (0x2108UL)

#define HUSKY_DIR_INSTRUCTION_CREATE_INDEX (0U)
#define HUSKY_DIR_INSTRUCTION_REGISTER     (1U)

#define HUSKY_DIR_MAX_NAME_LEN   (32U)
#define HUSKY_DIR_MAX_X_LEN      (24U)
#define HUSKY_DIR_MAX_GITHUB_LEN (40U)
#define HUSKY_DIR_MAX_PROFILES   (32U)

typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
    uchar index_program_seed[TN_SEED_SIZE];
    uint proof_size;
} husky_dir_create_args_t;

/* name_len name bytes, x_len X bytes, github_len GitHub bytes follow. */
typedef struct __attribute__((packed)) {
    uint instruction_type;
    ushort account_index;
    uchar name_len;
    uchar x_len;
    uchar github_len;
} husky_dir_register_args_t;

#define HUSKY_DIR_ACCOUNT_TYPE_INDEX_V1 ((uchar)1)

/* Profile record (131 bytes): owner pubkey (the only wallet that may
 * update it), then length-prefixed zero-padded fields. */
typedef struct __attribute__((packed)) {
    tn_pubkey_t owner_pubkey;
    uchar name_len;
    uchar name[HUSKY_DIR_MAX_NAME_LEN];
    uchar x_len;
    uchar x_handle[HUSKY_DIR_MAX_X_LEN];
    uchar github_len;
    uchar github[HUSKY_DIR_MAX_GITHUB_LEN];
} husky_dir_profile_t;

/* Index account (4233 bytes): type, profile_count, creator, profiles[32].
 * One profile per wallet: register scans for the fee payer's pubkey and
 * updates that record in place, otherwise appends a new one. */
typedef struct __attribute__((packed)) {
    uchar account_type;
    ulong profile_count;
    tn_pubkey_t creator_pubkey;
    husky_dir_profile_t profiles[HUSKY_DIR_MAX_PROFILES];
} husky_dir_index_t;
#endif
