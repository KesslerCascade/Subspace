#include "update/updatefetch.h"
#include <cx/format.h>
#include <cx/log.h>
#include <cx/platform/win.h>
#include <wincrypt.h>

#pragma comment(lib, "crypt32.lib")

bool certTrusted(const uint8* const* certs, const size_t* lens, int n)
{
    PCCERT_CHAIN_CONTEXT chain = NULL;
    PCCERT_CONTEXT cert        = NULL;
    bool ret                   = false;

    if (n < 1)
        return false;

    HCERTSTORE sent = CertOpenStore(CERT_STORE_PROV_MEMORY, 0, 0, 0, NULL);
    if (!sent)
        return false;
    for (int i = 0; i < n; i++) {
        CertAddEncodedCertificateToStore(sent,
                                         X509_ASN_ENCODING,
                                         certs[i],
                                         (DWORD)lens[i],
                                         CERT_STORE_ADD_ALWAYS,
                                         i == 0 ? &cert : NULL);
    }

    if (cert) {
        LPSTR usage          = szOID_PKIX_KP_SERVER_AUTH;
        CERT_CHAIN_PARA para = { .cbSize         = sizeof(para),
                                 .RequestedUsage = { .dwType = USAGE_MATCH_TYPE_AND,
                                                     .Usage  = { .cUsageIdentifier     = 1,
                                                                 .rgpszUsageIdentifier = &usage } } };

        if (CertGetCertificateChain(NULL, cert, NULL, sent, &para, 0, NULL, &chain)) {
            SSL_EXTRA_CERT_CHAIN_POLICY_PARA ssl = { .cbSize     = sizeof(ssl),
                                                     .dwAuthType = AUTHTYPE_SERVER };
            CERT_CHAIN_POLICY_PARA policy   = { .cbSize = sizeof(policy), .pvExtraPolicyPara = &ssl };
            CERT_CHAIN_POLICY_STATUS status = { .cbSize = sizeof(status) };

            // the name is checked elsewhere, as this isn't given one
            ret = CertVerifyCertificateChainPolicy(CERT_CHAIN_POLICY_SSL, chain, &policy, &status) &&
                status.dwError == 0;
            if (!ret)
                logFmt(Warn,
                       _S"Windows does not trust the server's certificate: 0x${0uint(8,hex)}",
                       stvar(uint32, status.dwError));
            CertFreeCertificateChain(chain);
        }
        CertFreeCertificateContext(cert);
    }
    CertCloseStore(sent, 0);
    return ret;
}
