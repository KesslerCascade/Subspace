#include "updateinfo.h"
#include <cx/container.h>
#include <cx/json.h>
#include <cx/log.h>
#include <cx/serialize.h>
#include <cx/ssdtree.h>
#include <cxtls_init.h>
#include <psa/crypto.h>
#include "updatekey.h"

#define PRODUCT       _S"Subspace"
#define KEY_SIZE      65   // 4, x and y
#define SIG_SIZE      64   // r and s

bool updateHasKey(strref key)
{
    return !strEmpty(key) || !strEmpty(updateKeys[0]);
}

static bool verifyWith(strref key, const uint8* sig, strref text)
{
    uint8 raw[KEY_SIZE];
    bool ret = false;

    if (strB64Decode(key, NULL, 0) != KEY_SIZE || strB64Decode(key, raw, KEY_SIZE) != KEY_SIZE)
        return false;

    psa_key_attributes_t attr = PSA_KEY_ATTRIBUTES_INIT;
    psa_set_key_type(&attr, PSA_KEY_TYPE_ECC_PUBLIC_KEY(PSA_ECC_FAMILY_SECP_R1));
    psa_set_key_bits(&attr, 256);
    psa_set_key_usage_flags(&attr, PSA_KEY_USAGE_VERIFY_MESSAGE);
    psa_set_key_algorithm(&attr, PSA_ALG_ECDSA(PSA_ALG_SHA_256));

    psa_key_id_t id = PSA_KEY_ID_NULL;
    if (psa_import_key(&attr, raw, KEY_SIZE, &id) == PSA_SUCCESS) {
        ret = psa_verify_message(id,
                                 PSA_ALG_ECDSA(PSA_ALG_SHA_256),
                                 (const uint8*)strC(text),
                                 strLen(text),
                                 sig,
                                 SIG_SIZE) == PSA_SUCCESS;
        psa_destroy_key(id);
    }
    return ret;
}

static bool verify(strref sigline, strref text, strref key)
{
    uint8 sig[SIG_SIZE];
    if (!tlsInit() || strB64Decode(sigline, NULL, 0) != SIG_SIZE ||
        strB64Decode(sigline, sig, SIG_SIZE) != SIG_SIZE)
        return false;

    if (!strEmpty(key))
        return verifyWith(key, sig, text);
    for (int i = 0; i < sizeof(updateKeys) / sizeof(updateKeys[0]); i++) {
        if (!strEmpty(updateKeys[i]) && verifyWith(updateKeys[i], sig, text))
            return true;
    }
    return false;
}

static bool readInfo(UpdateInfo* out, SSDNode* tree, bool test)
{
    string val = 0, path = 0;
    bool ret   = false;

    // a test has its files on this computer
    #define isUrl(s) (strBeginsWith(s, _S"https://") || (test && strBeginsWith(s, _S"http://")))

    ssdStringOut(tree, _S"product", &val);
    if (!strEq(val, PRODUCT))
        goto out;
    ssdStringOut(tree, _S"version", &out->version);
    ssdStringOut(tree, _S"page", &out->page);
    if (strEmpty(out->version) || !isUrl(out->page))
        goto out;

    strConcat(&path, _S"files/", UPDATE_PLATFORM);
    SSDNode* file = ssdSubtree(tree, path, SSD_Create_None);
    if (file) {
        ssdStringOut(file, _S"url", &out->url);
        ssdStringOut(file, _S"sha256", &val);
        out->size = ssdVal(int64, file, _S"size", 0);
        objRelease(&file);
        if (!isUrl(out->url) || out->size <= 0 ||
            strHexDecode(val, NULL, 0) != sizeof(out->sha256) ||
            strHexDecode(val, out->sha256, sizeof(out->sha256)) != sizeof(out->sha256))
            goto out;
    }
    ret = true;

out:
    #undef isUrl
    strDestroy(&val);
    strDestroy(&path);
    return ret;
}

bool updateInfoParse(UpdateInfo* out, strref text, strref key)
{
    string sig = 0, json = 0;
    bool ret   = false;

    int32 eol = strFind(text, 0, _S"\n");
    if (eol > 0) {
        strSubStr(&sig, text, 0, eol);
        strSubStr(&json, text, eol + 1, strEnd);
        strTrim(&sig, sig, NULL);
    }

    if (!verify(sig, json, key)) {
        logStr(Warn, _S"The file with the latest version is not signed with the right key");
    } else {
        StreamBuffer* sb = sbufCreate(4096);
        sbufStrPRegisterPull(sb, json);
        SSDNode* tree = jsonParseTree(sb);
        sbufRelease(&sb);
        ret = tree && readInfo(out, tree, !strEmpty(key));
        objRelease(&tree);
        if (!ret)
            logStr(Warn, _S"The file with the latest version is incomplete");
    }

    strDestroy(&sig);
    strDestroy(&json);
    return ret;
}

void updateInfoDestroy(UpdateInfo* info)
{
    strDestroy(&info->version);
    strDestroy(&info->page);
    strDestroy(&info->url);
}

int32 versionCompare(strref a, strref b)
{
    strref ver[2]    = { a, b };
    int32 num[2][3]  = { 0 };
    string series[2] = { 0 };
    string part      = 0;
    int32 ret        = 0;

    for (int i = 0; i < 2; i++) {
        // what comes after the dash makes it older than the version without
        int32 dash = strFind(ver[i], 0, _S"-");
        if (dash >= 0)
            strSubStr(&series[i], ver[i], dash + 1, strEnd);
        strSubStr(&part, ver[i], 0, dash >= 0 ? dash : strEnd);

        sa_string nums;
        saInit(&nums, string, 3);
        strSplit(&nums, part, _S".", true);
        for (int j = 0; j < 3 && j < saSize(nums); j++) {
            strToInt32(&num[i][j], nums.a[j], 10, true);
        }
        saDestroy(&nums);
    }

    for (int j = 0; j < 3 && ret == 0; j++) {
        ret = num[0][j] - num[1][j];
    }
    if (ret == 0 && strEmpty(series[0]) != strEmpty(series[1]))
        ret = strEmpty(series[0]) ? 1 : -1;
    else if (ret == 0)
        ret = strCmpi(series[0], series[1]);   // alpha, beta, rc

    strDestroy(&part);
    strDestroy(&series[0]);
    strDestroy(&series[1]);
    return ret;
}
