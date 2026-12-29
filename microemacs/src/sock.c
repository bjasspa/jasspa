/* -*- c -*-
 *
 * JASSPA MicroEmacs - www.jasspa.com
 * sock.c - Socket, HTTP(S) & FTP(S) routines.
 *
 * Copyright (C) 2020-2024 JASSPA (www.jasspa.com)
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the Free
 * Software Foundation; either version 2 of the License, or (at your option)
 * any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program; if not, write to the Free Software Foundation, Inc.,
 * 675 Mass Ave, Cambridge, MA 02139, USA.
 */

#ifdef _SOCKET
#ifdef _WIN32
/* winsock2.h must be included before WIN32_LEAN_AND_MEAN is defined */
#if (defined _MSC_VER) && (_MSC_VER < 1300)
#include <winsock.h>
#else
#include <winsock2.h>
#endif
#endif
#if defined(_MACOS) && MEOPT_OPENSSL
/* Security framework used to load the keychain trusted root certificates */
#include <CoreFoundation/CoreFoundation.h>
#include <Security/SecCertificate.h>
#include <Security/SecPolicy.h>
#include <Security/SecTrust.h>
#include <Security/SecTrustSettings.h>
#endif
#endif

#include "evers.h"
#include "emain.h"

#if MEOPT_SOCKET

#define meSOCKFLG_USE_DLL 1
#if meSOCKFLG_USE_DLL
#define OPENSSLFunc(f) sslF_##f
#else
#define OPENSSLFunc(f) f
#endif
#define MESOCK_STRINGQUT(str) #str
#define MESOCK_STRINGIFY(str) MESOCK_STRINGQUT(str)
#if meSOCKFLG_USE_DLL && defined(_MACOS)
/* macOS dlopen does not check bin directory, we need to explicitly check this first */
#define meSOCK_LIB_EXEPATH "@executable_path/"
#endif

#include <ctype.h>
#if MEOPT_OPENSSL
#include <openssl/ssl.h>
#include <openssl/x509v3.h>
#include <openssl/err.h>
#include <openssl/rand.h>
#endif

#ifdef _WIN32
#define meSockLibGetFunc   GetProcAddress
#define meSockGetError()   ((int) GetLastError())
#define meSocketGetError() ((int) WSAGetLastError())
#define meSocketOpen       socket
#define meSocketConnect    connect
#define meSocketClose      closesocket
#define meSocketSetOpt     setsockopt
#define meSocketRead       recv
#define meSocketWrite      send
#define meSocketShutdown   shutdown
#define meGetservbyname    getservbyname
#define meGethostbyname    gethostbyname
#define meInet_addr        inet_addr
#define meHtons            htons
#define meClock            GetTickCount
#define MESOCK_TIMEO_MULT  1000
#else
#include <errno.h>
#include <unistd.h>
#include <stdarg.h>
#include <dlfcn.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <fcntl.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/un.h>
#define meSockLibGetFunc   dlsym
#define meSockGetError()   ((int) (errno))
#define meSocketGetError() ((int) (errno))
#define meSocketOpen       socket
#define meSocketConnect    connect
#define meSocketClose      close
#define meSocketSetOpt     setsockopt
#define meSocketRead       recv
#define meSocketWrite      send
#define meSocketShutdown   shutdown
#define meGetservbyname    getservbyname
#define meGethostbyname    gethostbyname
#define meInet_addr        inet_addr
#define meHtons            htons
#define meClock            clock
#define MESOCK_TIMEO_MULT  1
#endif

#if MEOPT_OPENSSL

#if meSOCKFLG_USE_DLL

typedef BIO *(*meSOCKF_BIO_new)(const BIO_METHOD *type);
typedef int (*meSOCKF_BIO_free)(BIO *a);
typedef uint64_t (*meSOCKF_BIO_number_written)(BIO *bio);
typedef int (*meSOCKF_BIO_read)(BIO *b, void *data, int dlen);
typedef const BIO_METHOD *(*meSOCKF_BIO_s_mem)(void);
typedef void (*meSOCKF_CRYPTO_free)(void *ptr, const char *file, int line);
typedef void (*meSOCKF_ERR_clear_error)(void);
typedef char *(*meSOCKF_ERR_error_string)(unsigned long e, char *buf);
typedef unsigned long (*meSOCKF_ERR_get_error)(void);
typedef int (*meSOCKF_OPENSSL_sk_num)(const OPENSSL_STACK *);
typedef void *(*meSOCKF_OPENSSL_sk_value)(const OPENSSL_STACK *, int);
typedef void (*meSOCKF_OPENSSL_sk_pop_free)(OPENSSL_STACK *st, void (*func) (void *));
typedef const char *(*meSOCKF_RAND_file_name)(char *file, size_t num);
typedef int (*meSOCKF_RAND_load_file)(const char *file, long max_bytes);
typedef int (*meSOCKF_RAND_status)(void);
typedef const char *(*meSOCKF_SSL_CIPHER_get_name)(const SSL_CIPHER *c);
typedef long (*meSOCKF_SSL_CTX_ctrl)(SSL_CTX *ctx, int cmd, long larg, void *parg);
typedef void (*meSOCKF_SSL_CTX_free)(SSL_CTX *);
typedef X509_STORE *(*meSOCKF_SSL_CTX_get_cert_store)(const SSL_CTX *);
typedef int (*meSOCKF_SSL_CTX_load_verify_locations)(SSL_CTX *ctx, const char *CAfile, const char *CApath);
typedef SSL_CTX *(*meSOCKF_SSL_CTX_new)(const SSL_METHOD *meth);
typedef int (*meSOCKF_SSL_CTX_set1_param)(SSL_CTX *ctx, X509_VERIFY_PARAM *vpm);
typedef int (*meSOCKF_SSL_CTX_set_default_verify_paths)(SSL_CTX *ctx);
typedef uint64_t (*meSOCKF_SSL_CTX_set_options)(SSL_CTX *ctx,uint64_t opts);
typedef void (*meSOCKF_SSL_CTX_set_verify)(SSL_CTX *ctx, int mode, SSL_verify_cb callback);
typedef int (*meSOCKF_SSL_connect)(SSL *ssl);
typedef long (*meSOCKF_SSL_ctrl)(SSL *ssl, int cmd, long larg, void *parg);
typedef void (*meSOCKF_SSL_free)(SSL *ssl);
typedef const SSL_CIPHER *(*meSOCKF_SSL_get_current_cipher)(const SSL *s);
typedef int (*meSOCKF_SSL_get_error)(const SSL *s, int ret_code);
typedef X509 *(*meSOCKF_SSL_get_peer_certificate)(const SSL *s);
typedef long (*meSOCKF_SSL_get_verify_result)(const SSL *ssl);
typedef const char *(*meSOCKF_SSL_get_version)(const SSL *s);
typedef SSL *(*meSOCKF_SSL_new)(SSL_CTX *ctx);
typedef int (*meSOCKF_SSL_read)(SSL *ssl, void *buf, int num);
typedef int (*meSOCKF_SSL_set_fd)(SSL *s, int fd);
typedef int (*meSOCKF_SSL_shutdown)(SSL *s);
typedef int (*meSOCKF_SSL_write)(SSL *ssl, const void *buf, int num);
typedef SSL_SESSION *(*meSOCKF_SSL_get_session)(SSL *s);
typedef int (*meSOCKF_SSL_set_session)(SSL *s,SSL_SESSION *n);
typedef const SSL_METHOD *(*meSOCKF_TLS_client_method)(void);
typedef int (*meSOCKF_X509_NAME_print_ex)(BIO *out, const X509_NAME *nm, int indent, unsigned long flags);
typedef int (*meSOCKF_X509_STORE_add_cert)(X509_STORE *ctx, X509 *x);
typedef void (*meSOCKF_X509_VERIFY_PARAM_free)(X509_VERIFY_PARAM *param);
typedef X509_VERIFY_PARAM *(*meSOCKF_X509_VERIFY_PARAM_new)(void);
typedef int (*meSOCKF_X509_VERIFY_PARAM_set_flags)(X509_VERIFY_PARAM *param, unsigned long flags);
typedef void *(*meSOCKF_X509_get_ext_d2i)(const X509 *x, int nid, int *crit, int *idx);
typedef X509_NAME *(*meSOCKF_X509_get_issuer_name)(const X509 *a);
typedef X509_NAME *(*meSOCKF_X509_get_subject_name)(const X509 *a);
typedef const char *(*meSOCKF_X509_verify_cert_error_string)(long n);
typedef ASN1_OCTET_STRING *(*meSOCKF_a2i_IPADDRESS)(const char *ipasc);
typedef ASN1_STRING *(*meSOCKF_X509_NAME_ENTRY_get_data)(const X509_NAME_ENTRY *ne);
typedef X509_NAME_ENTRY *(*meSOCKF_X509_NAME_get_entry)(const X509_NAME *name, int loc);
typedef int (*meSOCKF_X509_NAME_get_index_by_NID)(X509_NAME *name, int nid, int lastpos);
typedef int (*meSOCKF_ASN1_STRING_length)(const ASN1_STRING *x);
typedef char *(*meSOCKF_X509_NAME_oneline)(const X509_NAME *a, char *buf, int size);
typedef int (*meSOCKF_X509_NAME_print_ex_fp)(FILE *fp, const X509_NAME *nm, int indent, unsigned long flags);
typedef int (*meSOCKF_ASN1_STRING_cmp)(const ASN1_STRING *a, const ASN1_STRING *b);
typedef int (*meSOCKF_ASN1_STRING_to_UTF8)(unsigned char **out, const ASN1_STRING *in);
typedef int (*meSOCKF_CONF_modules_load_file)(const char *filename, const char *appname, unsigned long flags);
typedef int (*meSOCKF_OPENSSL_init_ssl)(uint64_t opts, const OPENSSL_INIT_SETTINGS *settings);
typedef void (*meSOCKF_OPENSSL_load_builtin_modules)(void);
typedef int (*meSOCKF_RAND_poll)(void);
typedef const SSL_METHOD *(*meSOCKF_TLS_client_method)(void);
typedef long (*meSOCKF_SSL_get_verify_result)(const SSL *ssl);
typedef void (*meSOCKF_X509_free)(X509 *a);
typedef void (*meSOCKF_GENERAL_NAME_free)(GENERAL_NAME *a);
typedef void (*meSOCKF_CRYPTO_free)(void *ptr, const char *file, int line);
typedef void (*meSOCKF_ASN1_OCTET_STRING_free)(ASN1_OCTET_STRING *a);
typedef X509 *(*meSOCKF_d2i_X509)(X509 **a, const unsigned char **in, long len);
typedef int (*meSOCKF_X509_NAME_get_text_by_NID)(X509_NAME *name, int nid, char *buf, int len);

meSOCKF_ASN1_OCTET_STRING_free sslF_ASN1_OCTET_STRING_free;
meSOCKF_ASN1_STRING_cmp sslF_ASN1_STRING_cmp;
meSOCKF_ASN1_STRING_length sslF_ASN1_STRING_length;
meSOCKF_ASN1_STRING_to_UTF8 sslF_ASN1_STRING_to_UTF8;
meSOCKF_BIO_free sslF_BIO_free;
meSOCKF_BIO_new sslF_BIO_new;
meSOCKF_BIO_number_written sslF_BIO_number_written;
meSOCKF_BIO_read sslF_BIO_read;
meSOCKF_BIO_s_mem sslF_BIO_s_mem;
meSOCKF_CONF_modules_load_file sslF_CONF_modules_load_file;
meSOCKF_CRYPTO_free sslF_CRYPTO_free;
meSOCKF_CRYPTO_free sslF_CRYPTO_free;
meSOCKF_ERR_clear_error sslF_ERR_clear_error;
meSOCKF_ERR_error_string sslF_ERR_error_string;
meSOCKF_ERR_get_error sslF_ERR_get_error;
meSOCKF_GENERAL_NAME_free sslF_GENERAL_NAME_free;
meSOCKF_OPENSSL_init_ssl sslF_OPENSSL_init_ssl;
meSOCKF_OPENSSL_load_builtin_modules sslF_OPENSSL_load_builtin_modules;
meSOCKF_OPENSSL_sk_num sslF_OPENSSL_sk_num;
meSOCKF_OPENSSL_sk_value sslF_OPENSSL_sk_value;
meSOCKF_OPENSSL_sk_pop_free sslF_OPENSSL_sk_pop_free;
meSOCKF_RAND_file_name sslF_RAND_file_name;
meSOCKF_RAND_load_file sslF_RAND_load_file;
meSOCKF_RAND_poll sslF_RAND_poll;
meSOCKF_RAND_status sslF_RAND_status;
meSOCKF_SSL_CIPHER_get_name sslF_SSL_CIPHER_get_name;
meSOCKF_SSL_CTX_ctrl sslF_SSL_CTX_ctrl;
meSOCKF_SSL_CTX_free sslF_SSL_CTX_free;
meSOCKF_SSL_CTX_get_cert_store sslF_SSL_CTX_get_cert_store;
meSOCKF_SSL_CTX_load_verify_locations sslF_SSL_CTX_load_verify_locations;
meSOCKF_SSL_CTX_new sslF_SSL_CTX_new;
meSOCKF_SSL_CTX_set1_param sslF_SSL_CTX_set1_param;
meSOCKF_SSL_CTX_set_default_verify_paths sslF_SSL_CTX_set_default_verify_paths;
meSOCKF_SSL_CTX_set_options sslF_SSL_CTX_set_options;
meSOCKF_SSL_CTX_set_verify sslF_SSL_CTX_set_verify;
meSOCKF_SSL_connect sslF_SSL_connect;
meSOCKF_SSL_ctrl sslF_SSL_ctrl;
meSOCKF_SSL_free sslF_SSL_free;
meSOCKF_SSL_get_current_cipher sslF_SSL_get_current_cipher;
meSOCKF_SSL_get_error sslF_SSL_get_error;
meSOCKF_SSL_get_peer_certificate sslF_SSL_get_peer_certificate;
meSOCKF_SSL_get_verify_result sslF_SSL_get_verify_result;
meSOCKF_SSL_get_verify_result sslF_SSL_get_verify_result;
meSOCKF_SSL_get_version sslF_SSL_get_version;
meSOCKF_SSL_new sslF_SSL_new;
meSOCKF_SSL_read sslF_SSL_read;
meSOCKF_SSL_set_fd sslF_SSL_set_fd;
meSOCKF_SSL_shutdown sslF_SSL_shutdown;
meSOCKF_SSL_write sslF_SSL_write;
meSOCKF_SSL_get_session sslF_SSL_get_session;
meSOCKF_SSL_set_session sslF_SSL_set_session;
meSOCKF_TLS_client_method sslF_TLS_client_method;
meSOCKF_TLS_client_method sslF_TLS_client_method;
meSOCKF_X509_NAME_ENTRY_get_data sslF_X509_NAME_ENTRY_get_data;
meSOCKF_X509_NAME_get_entry sslF_X509_NAME_get_entry;
meSOCKF_X509_NAME_get_index_by_NID sslF_X509_NAME_get_index_by_NID;
meSOCKF_X509_NAME_oneline sslF_X509_NAME_oneline;
meSOCKF_X509_NAME_print_ex sslF_X509_NAME_print_ex;
meSOCKF_X509_NAME_print_ex_fp sslF_X509_NAME_print_ex_fp;
meSOCKF_X509_STORE_add_cert sslF_X509_STORE_add_cert;
meSOCKF_X509_VERIFY_PARAM_free sslF_X509_VERIFY_PARAM_free;
meSOCKF_X509_VERIFY_PARAM_new sslF_X509_VERIFY_PARAM_new;
meSOCKF_X509_VERIFY_PARAM_set_flags sslF_X509_VERIFY_PARAM_set_flags;
meSOCKF_X509_free sslF_X509_free;
meSOCKF_X509_get_ext_d2i sslF_X509_get_ext_d2i;
meSOCKF_X509_get_issuer_name sslF_X509_get_issuer_name;
meSOCKF_X509_get_subject_name sslF_X509_get_subject_name;
meSOCKF_X509_verify_cert_error_string sslF_X509_verify_cert_error_string;
meSOCKF_a2i_IPADDRESS sslF_a2i_IPADDRESS;
meSOCKF_d2i_X509 sslF_d2i_X509;
meSOCKF_X509_NAME_get_text_by_NID sslF_X509_NAME_get_text_by_NID;

static ossl_unused ossl_inline int sslF_sk_GENERAL_NAME_num(const STACK_OF(GENERAL_NAME) *sk)
{
    return OPENSSLFunc(OPENSSL_sk_num)((const OPENSSL_STACK *)sk);
}
static ossl_unused ossl_inline GENERAL_NAME *sslF_sk_GENERAL_NAME_value(const STACK_OF(GENERAL_NAME) *sk, int idx)
{
    return (GENERAL_NAME *) OPENSSLFunc(OPENSSL_sk_value)((const OPENSSL_STACK *)sk, idx);
}
static ossl_unused ossl_inline void sslF_sk_GENERAL_NAME_pop_free(STACK_OF(GENERAL_NAME) *sk, sk_GENERAL_NAME_freefunc freefunc)
{
    OPENSSLFunc(OPENSSL_sk_pop_free)((OPENSSL_STACK *)sk, (OPENSSL_sk_freefunc)freefunc);
}
#endif

static SSL_CTX *meSockCtx=NULL;
#endif
static meUByte meSockHasInit=0;
static int timeoutSnd=20 * MESOCK_TIMEO_MULT;
static int timeoutRcv=300 * MESOCK_TIMEO_MULT;



static meUByte *
strBase64Encode(meUByte *dd, meUByte *ss)
{
    meUByte c1, c2, c3;

    while((c1=*ss++) != '\0')
    {
        if((c2=*ss++) == '\0')
        {
            c3 = '\0';
            meStrBase64Encode3(dd,c1,c2,c3);
            dd += 2;
            *dd++ = '=';
            *dd++ = '=';
            break;
        }
        else if((c3=*ss++) == '\0')
        {
            meStrBase64Encode3(dd,c1,c2,c3);
            dd += 3;
            *dd++ = '=';
            break;
        }
        meStrBase64Encode3(dd,c1,c2,c3);
        dd += 4;
    }
    *dd = '\0';
    return dd;
}

#if MEOPT_OPENSSL
static void
meSockGetSSLErrors(meIo *io, meUByte *buff)
{
    if(io->urlOpts & meSOCKOPT_LOG_WARNING)
    {
        unsigned long err;
        while((err = OPENSSLFunc(ERR_get_error)()) != 0)
        {
            snprintf((char *) buff,meSOCK_BUFF_SIZE,"  OpenSSL: %s",OPENSSLFunc(ERR_error_string)(err,NULL));
            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,buff);
        }
    }
    else
        OPENSSLFunc(ERR_clear_error)();
}

static int
meSockInitPrng(meIo *io, meUByte *buff)
{
    const char *random_file;

    if(OPENSSLFunc(RAND_status)())
        return 0;

    /* Get the random file name using RAND_file_name. */
    buff[0] = '\0';
    if(((random_file = OPENSSLFunc(RAND_file_name)((char *) buff,meSOCK_BUFF_SIZE)) != NULL) && (random_file[0] != '\0'))
    {
        /* Seed at most 16k (apparently arbitrary value borrowed from
           curl) from random file. */
        OPENSSLFunc(RAND_load_file)(random_file,16384);
        if(OPENSSLFunc(RAND_status)())
            return 0;
    }
    OPENSSLFunc(RAND_poll)();
    if(OPENSSLFunc(RAND_status)())
        return 0;
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Could not seed PRNG");
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
    }
    meSockGetSSLErrors(io,buff);
    return -1;
}

static int
meSockIsValidIp4Address(const char *str, const char *end)
{
    int saw_digit = 0;
    int octets = 0;
    int val = 0;

    while (str < end)
    {
        int ch = *str++;

        if(ch >= '0' && ch <= '9')
        {
            val = val * 10 + (ch - '0');

            if(val > 255)
                return 0;
            if(!saw_digit)
            {
                if(++octets > 4)
                    return 0;
                saw_digit = 1;
            }
        }
        else if(ch == '.' && saw_digit)
        {
            if(octets == 4)
                return 0;
            val = 0;
            saw_digit = 0;
        }
        else
            return 0;
    }
    if(octets < 4)
        return 0;

    return 1;
}

#ifdef ENABLE_IPV6
static int
meSockIsValidIp6Address(const char *str, const char *end)
{
    /* Use lower-case for these to avoid clash with system headers.  */
    enum {
        ns_inaddrsz  = 4,
        ns_in6addrsz = 16,
        ns_int16sz   = 2
    };

    const char *curtok;
    int tp;
    const char *colonp;
    int saw_xdigit;
    unsigned int val;

    tp = 0;
    colonp = NULL;

    if(str == end)
        return 0;

    /* Leading :: requires some special handling. */
    if(*str == ':')
    {
        ++str;
        if(str == end || *str != ':')
            return 0;
    }

    curtok = str;
    saw_xdigit = 0;
    val = 0;

    while (str < end)
    {
        int ch = *str++;

        /* if ch is a number, add it to val. */
        if(c_isxdigit (ch))
        {
            val <<= 4;
            val |= XDIGIT_TO_NUM (ch);
            if(val > 0xffff)
                return 0;
            saw_xdigit = 1;
            continue;
        }

        /* if ch is a colon ... */
        if(ch == ':')
        {
            curtok = str;
            if(!saw_xdigit)
            {
                if(colonp != NULL)
                    return 0;
                colonp = str + tp;
                continue;
            }
            else if(str == end)
                return 0;
            if(tp > ns_in6addrsz - ns_int16sz)
                return 0;
            tp += ns_int16sz;
            saw_xdigit = 0;
            val = 0;
            continue;
        }

        /* if ch is a dot ... */
        if((ch == '.') && (tp <= ns_in6addrsz - ns_inaddrsz) &&
           (meSockIsValidIp4Address(curtok, end) == 1))
        {
            tp += ns_inaddrsz;
            saw_xdigit = 0;
            break;
        }

        return 0;
    }

    if(saw_xdigit)
    {
        if(tp > ns_in6addrsz - ns_int16sz)
            return 0;
        tp += ns_int16sz;
    }

    if(colonp != NULL)
    {
        if(tp == ns_in6addrsz)
            return 0;
        tp = ns_in6addrsz;
    }

    if(tp != ns_in6addrsz)
        return 0;

    return 1;
}
#endif

int
meSockIsValidIpAddress(const char *name)
{
    const char *endp;

    endp = name + strlen(name);
    if(meSockIsValidIp4Address(name,endp))
        return 1;
#ifdef ENABLE_IPV6
    if(meSockIsValidIp6Address (name, endp))
        return 1;
#endif
    return 0;
}
static void
meSockHostnameGetSni(const char *hostname, char *outBuff)
{
    size_t len = strlen(hostname);
    memcpy(outBuff,hostname,len);
    
    /* Remove trailing dot(s) to fix #47408.
     * Regarding RFC 6066 (SNI): The hostname is represented as a byte
     * string using ASCII encoding without a trailing dot. */
    while((len > 0) && (outBuff[len-1] == '.'))
        len--;
    outBuff[len] = 0;
}


#ifdef _WIN32
void
meSockInitSystemCaCert(meIo *io, SSL_CTX *sslCtx, char *rbuff)
{
    HCERTSTORE hStore;
    PCCERT_CONTEXT cCntx = NULL;
    const unsigned char *ce;
    X509 *x509;
    X509_STORE *store;
    char buf[128];
    int ii=1;

    if((store = OPENSSLFunc(SSL_CTX_get_cert_store)(sslCtx)) == NULL)
    {
        if(io->urlOpts & meSOCKOPT_LOG_WARNING)
            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to get SSL_CTX cert store");
        return;
    }

    do {
        // The Root store holds the main root CAs and the CA store holds any intermediate CAs - bail out if we can't open the Root
        if((hStore = CertOpenSystemStore(0,(ii) ? "Root":"CA")) == 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to open Root system cert store");
            return;
        }

        while((cCntx = CertEnumCertificatesInStore(hStore,cCntx)) != NULL)
        {
            //uncomment the line below if you want to see the certificates as pop ups
            //CryptUIDlgViewContext(CERT_STORE_CERTIFICATE_CONTEXT,cCntx,NULL,NULL,0,NULL);
            ce = cCntx->pbCertEncoded;
            x509 = OPENSSLFunc(d2i_X509)(NULL,&ce,cCntx->cbCertEncoded);
            if(x509)
            {
                OPENSSLFunc(X509_NAME_oneline)(OPENSSLFunc(X509_get_subject_name)(x509),buf,sizeof(buf));
                if(OPENSSLFunc(X509_STORE_add_cert)(store,x509) == 1)
                {
                    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                    {
                        snprintf(rbuff,meSOCK_BUFF_SIZE,"OpenSSL: Loaded & added Windows Root certificate for: subject='%s'",buf);
                        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) rbuff);
                    }
                }
                else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf(rbuff,meSOCK_BUFF_SIZE,"OpenSSL: Loaded but failed to added Windows Root certificate for: subject='%s'",buf);
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) rbuff);
                }
                OPENSSLFunc(X509_free)(x509);
            }
            else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to generate x509 for Windows Root certificate");
        }
        CertCloseStore(hStore,0);
    } while(--ii >= 0);
}
#elif (defined _MACOS)
/* Returns the trust setting of a certificate in the given admin or user trust settings domain for
 * use as an SSL server root, 1 if trusted as a root, -1 if denied ('Never Trust') or 0 if
 * unspecified. Settings restricted to another policy (e.g. S/MIME), to a specific application or
 * to a specific host name are ignored */
static int
meSockMacTrustSetting(SecCertificateRef cert, SecTrustSettingsDomain domain)
{
    CFArrayRef settings=NULL;
    CFDictionaryRef dict, props;
    SecPolicyRef policy;
    CFNumberRef num;
    CFStringRef oid;
    SInt32 result;
    CFIndex ii, cnt;
    int ret=0, skip;

    if((SecTrustSettingsCopyTrustSettings(cert,domain,&settings) != errSecSuccess) || (settings == NULL))
        return 0;
    /* an empty settings array means always trust this certificate as a root */
    if((cnt = CFArrayGetCount(settings)) == 0)
        ret = 1;
    for(ii=0 ; ii<cnt ; ii++)
    {
        dict = (CFDictionaryRef) CFArrayGetValueAtIndex(settings,ii);
        if(CFDictionaryContainsKey(dict,kSecTrustSettingsApplication) ||
           CFDictionaryContainsKey(dict,kSecTrustSettingsPolicyString))
            continue;
        if((policy = (SecPolicyRef) CFDictionaryGetValue(dict,kSecTrustSettingsPolicy)) != NULL)
        {
            skip = 1;
            if((props = SecPolicyCopyProperties(policy)) != NULL)
            {
                if(((oid = (CFStringRef) CFDictionaryGetValue(props,kSecPolicyOid)) != NULL) &&
                   CFEqual(oid,kSecPolicyAppleSSL))
                    skip = 0;
                CFRelease(props);
            }
            if(skip)
                continue;
        }
        /* the result defaults to trust root when not given */
        result = kSecTrustSettingsResultTrustRoot;
        if((num = (CFNumberRef) CFDictionaryGetValue(dict,kSecTrustSettingsResult)) != NULL)
            CFNumberGetValue(num,kCFNumberSInt32Type,&result);
        if(result == kSecTrustSettingsResultDeny)
        {
            ret = -1;
            break;
        }
        if((result == kSecTrustSettingsResultTrustRoot) || (result == kSecTrustSettingsResultTrustAsRoot))
            ret = 1;
    }
    CFRelease(settings);
    return ret;
}

/* Add the macOS trusted root certificates to the OpenSSL cert store, these are the system root CAs
 * and any certificates the admin or user has set to be trusted */
void
meSockInitSystemCaCert(meIo *io, SSL_CTX *sslCtx, char *rbuff)
{
    static const SecTrustSettingsDomain domains[2] = { kSecTrustSettingsDomainUser, kSecTrustSettingsDomainAdmin };
    CFMutableArrayRef trusted, denied;
    CFArrayRef certs;
    SecCertificateRef cert;
    CFDataRef data;
    const unsigned char *ce;
    X509 *x509;
    X509_STORE *store;
    CFIndex ii, cnt;
    char buf[128];
    int dd, ts, added=0;

    if((store = OPENSSLFunc(SSL_CTX_get_cert_store)(sslCtx)) == NULL)
    {
        if(io->urlOpts & meSOCKOPT_LOG_WARNING)
            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to get SSL_CTX cert store");
        return;
    }
    trusted = CFArrayCreateMutable(NULL,0,&kCFTypeArrayCallBacks);
    denied = CFArrayCreateMutable(NULL,0,&kCFTypeArrayCallBacks);
    if((trusted == NULL) || (denied == NULL))
    {
        if(trusted != NULL)
            CFRelease(trusted);
        if(denied != NULL)
            CFRelease(denied);
        return;
    }
    /* Get the user & admin set trust certificates, these may also deny a system root */
    for(dd=0 ; dd<2 ; dd++)
    {
        if((SecTrustSettingsCopyCertificates(domains[dd],&certs) == errSecSuccess) && (certs != NULL))
        {
            cnt = CFArrayGetCount(certs);
            for(ii=0 ; ii<cnt ; ii++)
            {
                cert = (SecCertificateRef) CFArrayGetValueAtIndex(certs,ii);
                if((ts = meSockMacTrustSetting(cert,domains[dd])) > 0)
                    CFArrayAppendValue(trusted,cert);
                else if(ts < 0)
                    CFArrayAppendValue(denied,cert);
            }
            CFRelease(certs);
        }
    }
    /* Get the system root CAs */
    if((SecTrustCopyAnchorCertificates(&certs) == errSecSuccess) && (certs != NULL))
    {
        CFArrayAppendArray(trusted,certs,CFRangeMake(0,CFArrayGetCount(certs)));
        CFRelease(certs);
    }
    else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
        ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to get macOS system root certificates");

    cnt = CFArrayGetCount(trusted);
    for(ii=0 ; ii<cnt ; ii++)
    {
        cert = (SecCertificateRef) CFArrayGetValueAtIndex(trusted,ii);
        if(CFArrayContainsValue(denied,CFRangeMake(0,CFArrayGetCount(denied)),cert) ||
           ((data = SecCertificateCopyData(cert)) == NULL))
            continue;
        ce = CFDataGetBytePtr(data);
        x509 = OPENSSLFunc(d2i_X509)(NULL,&ce,CFDataGetLength(data));
        CFRelease(data);
        if(x509)
        {
            OPENSSLFunc(X509_NAME_oneline)(OPENSSLFunc(X509_get_subject_name)(x509),buf,sizeof(buf));
            if(OPENSSLFunc(X509_STORE_add_cert)(store,x509) == 1)
            {
                added++;
                if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                {
                    snprintf(rbuff,meSOCK_BUFF_SIZE,"OpenSSL: Loaded & added macOS root certificate for: subject='%s'",buf);
                    ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) rbuff);
                }
            }
            else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
            {
                snprintf(rbuff,meSOCK_BUFF_SIZE,"OpenSSL: Loaded but failed to add macOS root certificate for: subject='%s'",buf);
                ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) rbuff);
            }
            OPENSSLFunc(X509_free)(x509);
        }
        else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "OpenSSL: Failed to generate x509 for macOS root certificate");
    }
    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
    {
        snprintf(rbuff,meSOCK_BUFF_SIZE,"OpenSSL: Added %d of %d macOS root certificates (%d denied)",added,(int) cnt,(int) CFArrayGetCount(denied));
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) rbuff);
    }
    CFRelease(trusted);
    CFRelease(denied);
}
#endif

#if meSOCKFLG_USE_DLL
/* Looks for an OpenSSL library with the find-file callback, which can install it by downloading the package with a find-file
 * which uses meior, possibly this io. The callback is given a clean io so it does not use or pool this request's connection, or
 * free its header buffer, either would be stale when io is restored, what the callback leaves is released. Returns 1 if found */
static int
meSockLibLookup(meIo *io, const char *name, char *fname)
{
    meIo tio;
    int ret;

    memcpy(&tio,io,sizeof(meIo));
    memset(io,0,sizeof(meIo));
    io->fp = meBadFile;
    ret = fileLookup((meUByte *) name,0,NULL,meFL_CALLBACK,(meUByte *) fname);
    if(io->conn != NULL)
    {
        meSockConnectPark(io);
        if(io->conn != NULL)
            meFree(io->conn);
    }
    meNullFree(io->hdrBuf);
    memcpy(io,&tio,sizeof(meIo));
    return ret;
}

#if !(defined _WIN32) && !(defined meSOCK_LIB_EXEPATH)
#define meSOCK_LIB_EXEDIR 1
/* Opens OpenSSL library name from the executable's directory, where the OpenSSL package installs
 * it. dlopen does not look there, and it is tried after the system's copy, which gets the
 * system's security fixes and CA certificate location */
static void *
meSockLibOpenExeDir(const char *name)
{
    char fname[meBUF_SIZE_MAX], *ss;
    size_t ll;

    if((meProgName == NULL) || ((ss = strrchr((char *) meProgName,DIR_CHAR)) == NULL) ||
       ((ll = (size_t) (ss - (char *) meProgName) + 1) + strlen(name) >= sizeof(fname)))
        return NULL;
    memcpy(fname,meProgName,ll);
    strcpy(fname+ll,name);
    return dlopen(fname,RTLD_LOCAL|RTLD_LAZY);
}
#endif
#endif

int
meSockInit(meIo *io, meUByte *buff)
{
#if meSOCKFLG_USE_DLL
#ifdef _WIN32
    HINSTANCE libHandle;
#else
    void *libHandle;
#endif
#endif
    SSL_METHOD const *meth;
#ifdef X509_V_FLAG_PARTIAL_CHAIN
    X509_VERIFY_PARAM *param;
#endif
    if(meSockCtx != NULL)
        /* The SSL has already been initialized. */
        return 1;

#if meSOCKFLG_USE_DLL
    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) "About to get OpenSSL functions");
#ifdef _WIN32
    libHandle = LoadLibrary(MESOCK_STRINGIFY(_OPENSSLCNM));
#else
#ifdef meSOCK_LIB_EXEPATH
    if((libHandle = dlopen(meSOCK_LIB_EXEPATH MESOCK_STRINGIFY(_OPENSSLCNM),RTLD_LOCAL|RTLD_LAZY)) == NULL)
#endif
        libHandle = dlopen(MESOCK_STRINGIFY(_OPENSSLCNM),RTLD_LOCAL|RTLD_LAZY);
#ifdef meSOCK_LIB_EXEDIR
    if(libHandle == NULL)
        libHandle = meSockLibOpenExeDir(MESOCK_STRINGIFY(_OPENSSLCNM));
#endif
#endif
    if(libHandle == NULL)
    {
        char fname[meBUF_SIZE_MAX];
        if(meSockLibLookup(io,MESOCK_STRINGIFY(_OPENSSLCNM),fname))
        {
#ifdef _WIN32
            libHandle = LoadLibrary(fname);
#else
            libHandle = dlopen(fname,RTLD_LOCAL|RTLD_LAZY);
#endif
        }
        if(libHandle == NULL)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to load " MESOCK_STRINGIFY(_OPENSSLCNM) " library - OpenSSL installed? (%d)",meSockGetError());
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
            return -1;
        }
    }
    if(((sslF_ASN1_OCTET_STRING_free = (meSOCKF_ASN1_OCTET_STRING_free) meSockLibGetFunc(libHandle,"ASN1_OCTET_STRING_free")) == NULL) ||
       ((sslF_ASN1_STRING_cmp = (meSOCKF_ASN1_STRING_cmp) meSockLibGetFunc(libHandle,"ASN1_STRING_cmp")) == NULL) ||
       ((sslF_ASN1_STRING_length = (meSOCKF_ASN1_STRING_length) meSockLibGetFunc(libHandle,"ASN1_STRING_length")) == NULL) ||
       ((sslF_ASN1_STRING_to_UTF8 = (meSOCKF_ASN1_STRING_to_UTF8) meSockLibGetFunc(libHandle,"ASN1_STRING_to_UTF8")) == NULL) ||
       ((sslF_BIO_free = (meSOCKF_BIO_free) meSockLibGetFunc(libHandle,"BIO_free")) == NULL) ||
       ((sslF_BIO_new = (meSOCKF_BIO_new) meSockLibGetFunc(libHandle,"BIO_new")) == NULL) ||
       ((sslF_BIO_number_written = (meSOCKF_BIO_number_written) meSockLibGetFunc(libHandle,"BIO_number_written")) == NULL) ||
       ((sslF_BIO_read = (meSOCKF_BIO_read) meSockLibGetFunc(libHandle,"BIO_read")) == NULL) ||
       ((sslF_BIO_s_mem = (meSOCKF_BIO_s_mem) meSockLibGetFunc(libHandle,"BIO_s_mem")) == NULL) ||
       ((sslF_CONF_modules_load_file = (meSOCKF_CONF_modules_load_file) meSockLibGetFunc(libHandle,"CONF_modules_load_file")) == NULL) ||
       ((sslF_CRYPTO_free = (meSOCKF_CRYPTO_free) meSockLibGetFunc(libHandle,"CRYPTO_free")) == NULL) ||
       ((sslF_ERR_clear_error = (meSOCKF_ERR_clear_error) meSockLibGetFunc(libHandle,"ERR_clear_error")) == NULL) ||
       ((sslF_ERR_error_string = (meSOCKF_ERR_error_string) meSockLibGetFunc(libHandle,"ERR_error_string")) == NULL) ||
       ((sslF_ERR_get_error = (meSOCKF_ERR_get_error) meSockLibGetFunc(libHandle,"ERR_get_error")) == NULL) ||
       ((sslF_GENERAL_NAME_free = (meSOCKF_GENERAL_NAME_free) meSockLibGetFunc(libHandle,"GENERAL_NAME_free")) == NULL) ||
       ((sslF_OPENSSL_load_builtin_modules = (meSOCKF_OPENSSL_load_builtin_modules) meSockLibGetFunc(libHandle,"OPENSSL_load_builtin_modules")) == NULL) ||
       ((sslF_OPENSSL_sk_num = (meSOCKF_OPENSSL_sk_num) meSockLibGetFunc(libHandle,"OPENSSL_sk_num")) == NULL) ||
       ((sslF_OPENSSL_sk_pop_free = (meSOCKF_OPENSSL_sk_pop_free) meSockLibGetFunc(libHandle,"OPENSSL_sk_pop_free")) == NULL) ||
       ((sslF_OPENSSL_sk_value = (meSOCKF_OPENSSL_sk_value) meSockLibGetFunc(libHandle,"OPENSSL_sk_value")) == NULL) ||
       ((sslF_RAND_file_name = (meSOCKF_RAND_file_name) meSockLibGetFunc(libHandle,"RAND_file_name")) == NULL) ||
       ((sslF_RAND_load_file = (meSOCKF_RAND_load_file) meSockLibGetFunc(libHandle,"RAND_load_file")) == NULL) ||
       ((sslF_RAND_poll = (meSOCKF_RAND_poll) meSockLibGetFunc(libHandle,"RAND_poll")) == NULL) ||
       ((sslF_RAND_status = (meSOCKF_RAND_status) meSockLibGetFunc(libHandle,"RAND_status")) == NULL) ||
       ((sslF_X509_NAME_ENTRY_get_data = (meSOCKF_X509_NAME_ENTRY_get_data) meSockLibGetFunc(libHandle,"X509_NAME_ENTRY_get_data")) == NULL) ||
       ((sslF_X509_NAME_get_entry = (meSOCKF_X509_NAME_get_entry) meSockLibGetFunc(libHandle,"X509_NAME_get_entry")) == NULL) ||
       ((sslF_X509_NAME_get_index_by_NID = (meSOCKF_X509_NAME_get_index_by_NID) meSockLibGetFunc(libHandle,"X509_NAME_get_index_by_NID")) == NULL) ||
       ((sslF_X509_NAME_get_text_by_NID = (meSOCKF_X509_NAME_get_text_by_NID) meSockLibGetFunc(libHandle,"X509_NAME_get_text_by_NID")) == NULL) ||
       ((sslF_X509_NAME_oneline = (meSOCKF_X509_NAME_oneline) meSockLibGetFunc(libHandle,"X509_NAME_oneline")) == NULL) ||
       ((sslF_X509_NAME_print_ex = (meSOCKF_X509_NAME_print_ex) meSockLibGetFunc(libHandle,"X509_NAME_print_ex")) == NULL) ||
       ((sslF_X509_NAME_print_ex_fp = (meSOCKF_X509_NAME_print_ex_fp) meSockLibGetFunc(libHandle,"X509_NAME_print_ex_fp")) == NULL) ||
       ((sslF_X509_STORE_add_cert = (meSOCKF_X509_STORE_add_cert) meSockLibGetFunc(libHandle,"X509_STORE_add_cert")) == NULL) ||
       ((sslF_X509_VERIFY_PARAM_free = (meSOCKF_X509_VERIFY_PARAM_free) meSockLibGetFunc(libHandle,"X509_VERIFY_PARAM_free")) == NULL) ||
       ((sslF_X509_VERIFY_PARAM_new = (meSOCKF_X509_VERIFY_PARAM_new) meSockLibGetFunc(libHandle,"X509_VERIFY_PARAM_new")) == NULL) ||
       ((sslF_X509_VERIFY_PARAM_set_flags = (meSOCKF_X509_VERIFY_PARAM_set_flags) meSockLibGetFunc(libHandle,"X509_VERIFY_PARAM_set_flags")) == NULL) ||
       ((sslF_X509_free = (meSOCKF_X509_free) meSockLibGetFunc(libHandle,"X509_free")) == NULL) ||
       ((sslF_X509_get_ext_d2i = (meSOCKF_X509_get_ext_d2i) meSockLibGetFunc(libHandle,"X509_get_ext_d2i")) == NULL) ||
       ((sslF_X509_get_issuer_name = (meSOCKF_X509_get_issuer_name) meSockLibGetFunc(libHandle,"X509_get_issuer_name")) == NULL) ||
       ((sslF_X509_get_subject_name = (meSOCKF_X509_get_subject_name) meSockLibGetFunc(libHandle,"X509_get_subject_name")) == NULL) ||
       ((sslF_X509_verify_cert_error_string = (meSOCKF_X509_verify_cert_error_string) meSockLibGetFunc(libHandle,"X509_verify_cert_error_string")) == NULL) ||
       ((sslF_a2i_IPADDRESS = (meSOCKF_a2i_IPADDRESS) meSockLibGetFunc(libHandle,"a2i_IPADDRESS")) == NULL) ||
       ((sslF_d2i_X509 = (meSOCKF_d2i_X509) meSockLibGetFunc(libHandle,"d2i_X509")) == NULL))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to load libcrypto functions (%d)",meSockGetError());
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
        }
        return -2;
    }

#ifdef _WIN32
    libHandle = LoadLibrary(MESOCK_STRINGIFY(_OPENSSLLNM));
#else
#ifdef meSOCK_LIB_EXEPATH
    if((libHandle = dlopen(meSOCK_LIB_EXEPATH MESOCK_STRINGIFY(_OPENSSLLNM),RTLD_LOCAL|RTLD_LAZY)) == NULL)
#endif
        libHandle = dlopen(MESOCK_STRINGIFY(_OPENSSLLNM),RTLD_LOCAL|RTLD_LAZY);
#ifdef meSOCK_LIB_EXEDIR
    if(libHandle == NULL)
        libHandle = meSockLibOpenExeDir(MESOCK_STRINGIFY(_OPENSSLLNM));
#endif
#endif
    if(libHandle == NULL)
    {
        char fname[meBUF_SIZE_MAX];
        if(meSockLibLookup(io,MESOCK_STRINGIFY(_OPENSSLLNM),fname))
        {
#ifdef _WIN32
            libHandle = LoadLibrary(fname);
#else
            libHandle = dlopen(fname,RTLD_LOCAL|RTLD_LAZY);
#endif
        }
        if(libHandle == NULL)
        {
            snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to load " MESOCK_STRINGIFY(_OPENSSLLNM) " library - OpenSSL installed? (%d)",meSockGetError());
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            return -3;
        }
    }
    if(((sslF_OPENSSL_init_ssl = (meSOCKF_OPENSSL_init_ssl) meSockLibGetFunc(libHandle,"OPENSSL_init_ssl")) == NULL) ||
       ((sslF_SSL_CIPHER_get_name = (meSOCKF_SSL_CIPHER_get_name) meSockLibGetFunc(libHandle,"SSL_CIPHER_get_name")) == NULL) ||
       ((sslF_SSL_CTX_ctrl = (meSOCKF_SSL_CTX_ctrl) meSockLibGetFunc(libHandle,"SSL_CTX_ctrl")) == NULL) ||
       ((sslF_SSL_CTX_free = (meSOCKF_SSL_CTX_free) meSockLibGetFunc(libHandle,"SSL_CTX_free")) == NULL) ||
       ((sslF_SSL_CTX_get_cert_store = (meSOCKF_SSL_CTX_get_cert_store) meSockLibGetFunc(libHandle,"SSL_CTX_get_cert_store")) == NULL) ||
       ((sslF_SSL_CTX_load_verify_locations = (meSOCKF_SSL_CTX_load_verify_locations) meSockLibGetFunc(libHandle,"SSL_CTX_load_verify_locations")) == NULL) ||
       ((sslF_SSL_CTX_new = (meSOCKF_SSL_CTX_new) meSockLibGetFunc(libHandle,"SSL_CTX_new")) == NULL) ||
       ((sslF_SSL_CTX_set1_param = (meSOCKF_SSL_CTX_set1_param) meSockLibGetFunc(libHandle,"SSL_CTX_set1_param")) == NULL) ||
       ((sslF_SSL_CTX_set_default_verify_paths = (meSOCKF_SSL_CTX_set_default_verify_paths) meSockLibGetFunc(libHandle,"SSL_CTX_set_default_verify_paths")) == NULL) ||
       ((sslF_SSL_CTX_set_options = (meSOCKF_SSL_CTX_set_options) meSockLibGetFunc(libHandle,"SSL_CTX_set_options")) == NULL) ||
       ((sslF_SSL_CTX_set_verify = (meSOCKF_SSL_CTX_set_verify) meSockLibGetFunc(libHandle,"SSL_CTX_set_verify")) == NULL) ||
       ((sslF_SSL_connect = (meSOCKF_SSL_connect) meSockLibGetFunc(libHandle,"SSL_connect")) == NULL) ||
       ((sslF_SSL_ctrl = (meSOCKF_SSL_ctrl) meSockLibGetFunc(libHandle,"SSL_ctrl")) == NULL) ||
       ((sslF_SSL_free = (meSOCKF_SSL_free) meSockLibGetFunc(libHandle,"SSL_free")) == NULL) ||
       ((sslF_SSL_get_current_cipher = (meSOCKF_SSL_get_current_cipher) meSockLibGetFunc(libHandle,"SSL_get_current_cipher")) == NULL) ||
       ((sslF_SSL_get_error = (meSOCKF_SSL_get_error) meSockLibGetFunc(libHandle,"SSL_get_error")) == NULL) ||
       ((sslF_SSL_get_verify_result = (meSOCKF_SSL_get_verify_result) meSockLibGetFunc(libHandle,"SSL_get_verify_result")) == NULL) ||
       ((sslF_SSL_get_version = (meSOCKF_SSL_get_version) meSockLibGetFunc(libHandle,"SSL_get_version")) == NULL) ||
       ((sslF_SSL_new = (meSOCKF_SSL_new) meSockLibGetFunc(libHandle,"SSL_new")) == NULL) ||
       ((sslF_SSL_read = (meSOCKF_SSL_read) meSockLibGetFunc(libHandle,"SSL_read")) == NULL) ||
       ((sslF_SSL_set_fd = (meSOCKF_SSL_set_fd) meSockLibGetFunc(libHandle,"SSL_set_fd")) == NULL) ||
       ((sslF_SSL_shutdown = (meSOCKF_SSL_shutdown) meSockLibGetFunc(libHandle,"SSL_shutdown")) == NULL) ||
       ((sslF_SSL_write = (meSOCKF_SSL_write) meSockLibGetFunc(libHandle,"SSL_write")) == NULL) ||
       ((sslF_SSL_get_session = (meSOCKF_SSL_get_session) meSockLibGetFunc(libHandle,"SSL_get_session")) == NULL) ||
       ((sslF_SSL_set_session = (meSOCKF_SSL_set_session) meSockLibGetFunc(libHandle,"SSL_set_session")) == NULL) ||
       ((sslF_TLS_client_method = (meSOCKF_TLS_client_method) meSockLibGetFunc(libHandle,"TLS_client_method")) == NULL) ||
       (((sslF_SSL_get_peer_certificate = (meSOCKF_SSL_get_peer_certificate) meSockLibGetFunc(libHandle,"SSL_get1_peer_certificate")) == NULL) &&
        ((sslF_SSL_get_peer_certificate = (meSOCKF_SSL_get_peer_certificate) meSockLibGetFunc(libHandle,"SSL_get_peer_certificate")) == NULL)) ||
       0)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to load libssl functions (%d)",meSockGetError());
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
        }
        return -4;
    }
#endif

    /* Init the PRNG.  If that fails, bail out.  */
    if(meSockInitPrng(io,buff) < 0)
        return -7;

    OPENSSLFunc(OPENSSL_load_builtin_modules)();
    OPENSSLFunc(CONF_modules_load_file)(NULL,NULL,CONF_MFLAGS_DEFAULT_SECTION|CONF_MFLAGS_IGNORE_MISSING_FILE);
    OPENSSLFunc(OPENSSL_init_ssl)(0, NULL);

    meth = OPENSSLFunc(TLS_client_method)();
    meSockCtx = OPENSSLFunc(SSL_CTX_new)(meth);
    if(!meSockCtx)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create SSL context");
        meSockGetSSLErrors(io,buff);
        return -8;
    }

    OPENSSLFunc(SSL_CTX_set_default_verify_paths)(meSockCtx);
    OPENSSLFunc(SSL_CTX_load_verify_locations)(meSockCtx, NULL,NULL);
#if (defined _WIN32) || (defined _MACOS)
    // load windows / macOS system ca certs
    meSockInitSystemCaCert(io,meSockCtx,(char *) buff);
#endif

#ifdef X509_V_FLAG_PARTIAL_CHAIN
    /* Set X509_V_FLAG_PARTIAL_CHAIN to allow the client to anchor trust in
     * a non-self-signed certificate. This defies RFC 4158 (Path Building)
     * which defines a trust anchor in terms of a self-signed certificate.
     * However, it substantially reduces attack surface by pruning the tree
     * of unneeded trust points. For example, the cross-certified
     * Let's Encrypt X3 CA, which protects gnu.org and appears as an
     * intermediate CA to clients, can be used as a trust anchor without
     * the entire IdentTrust PKI.
     */
    param = OPENSSLFunc(X509_VERIFY_PARAM_new)();
    if(param)
    {
        /* We only want X509_V_FLAG_PARTIAL_CHAIN, but the OpenSSL docs
         * say to use X509_V_FLAG_TRUSTED_FIRST also. It looks like
         * X509_V_FLAG_TRUSTED_FIRST applies to a collection of trust
         * anchors and not a single trust anchor.
         */
        (void) OPENSSLFunc(X509_VERIFY_PARAM_set_flags)(param, X509_V_FLAG_TRUSTED_FIRST | X509_V_FLAG_PARTIAL_CHAIN);
        if(OPENSSLFunc(SSL_CTX_set1_param)(meSockCtx, param) == 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: Failed set trust to partial chain");
        }
        /* We continue on error */
        OPENSSLFunc(X509_VERIFY_PARAM_free)(param);
    }
    else if(io->urlOpts & meSOCKOPT_LOG_WARNING)
    {
        ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: Failed to allocate verification param");
        /* We continue on error */
    }
#endif

    /* SSL_VERIFY_NONE instructs OpenSSL not to abort SSL_connect if the certificate is invalid. We
     * verify the certificate separately in meSockCheckCertificate, which provides much better
     * diagnostics than examining the error stack after a failed SSL_connect. */
    OPENSSLFunc(SSL_CTX_set_verify)(meSockCtx, SSL_VERIFY_NONE, NULL);


    /* The OpenSSL library can handle renegotiations automatically, so tell it to do so. */
    OPENSSLFunc(SSL_CTX_ctrl)(meSockCtx,SSL_CTRL_MODE,SSL_MODE_AUTO_RETRY,NULL);

#ifdef SSL_OP_IGNORE_UNEXPECTED_EOF
    /* IIS can still send non-chunked responses without a content-length, this triggers an EOF error in v3+ so ignore for now, could turn into an option */
    OPENSSLFunc(SSL_CTX_set_options)(meSockCtx,SSL_OP_IGNORE_UNEXPECTED_EOF);
#endif    
    return 0;
}

#define ASTERISK_EXCLUDES_DOT   /* mandated by rfc2818 */

/* Return true is STRING (case-insensitively) matches PATTERN, false otherwise. The recognized
 * wildcard character is "*", which matches any character in STRING except ".". Any number of the
 * "*" wildcard may be present in the pattern.
 *
 * This is used to match of hosts as indicated in rfc2818:
 *
 *      Names may contain the wildcard character * which is considered to match any single domain
 *      name component or component fragment. E.g., *.a.com matches foo.a.com but not bar.foo.a.com.
 *      f*.com matches foo.com but not bar.com [or foo.bar.com].
 *
 * If the pattern contain no wildcards, pattern_match(a, b) is equivalent to !strcasecmp(a, b).
 */

static int
meSockPatternMatch(const char *pattern, const char *string)
{
    const char *p = pattern, *n = string;
    char c;
    for (; (c = tolower(*p++)) != '\0'; n++)
    {
        if(c == '*')
        {
            for(c = tolower(*p); c == '*'; c = tolower(*++p))
                ;
            for(; *n != '\0'; n++)
            {
                if(tolower(*n) == c && meSockPatternMatch(p, n))
                    return 1;
#ifdef ASTERISK_EXCLUDES_DOT
                else if(*n == '.')
                    return 0;
#endif
            }
            return (c == '\0');
        }
        else if(c != tolower(*n))
            return 0;
    }
    return *n == '\0';
}

static char *
meSockGetRfc2253FormattedName(X509_NAME *name)
{
    int len;
    char *out=NULL;
    BIO* b;

    if((b = OPENSSLFunc(BIO_new)(OPENSSLFunc(BIO_s_mem)())))
    {
        if((OPENSSLFunc(X509_NAME_print_ex)(b,name,0,XN_FLAG_RFC2253) >= 0) &&
           ((len = (int) OPENSSLFunc(BIO_number_written)(b)) > 0) &&
           ((out = malloc(len+1)) != NULL))
        {
            OPENSSLFunc(BIO_read)(b,out,len);
            out[len] = 0;
        }
        OPENSSLFunc(BIO_free)(b);
    }

    return out;
}

int
meSockCheckCertificate(meIo *io, const char *sniHost, meUByte *rbuff)
{
    X509 *cert;
    GENERAL_NAMES *subjectAltNames;
    char common_name[256];
    long vresult;
    int ret, alt_name_checked = 0;
    const char *severityLbl;
    meUByte logType;
#if 0
    int pinsuccess = opt.pinnedpubkey == NULL;
    /* The user explicitly said to not check for the certificate.  */
    if((io->urlOpts == meSOCKOPT_IGN_CRT_ERR) && pinsuccess)
        return success;
#else
    if(io->urlOpts == meSOCKOPT_IGN_CRT_ERR)
        /* don't error and no logging - so stop now */
        return 1;
#endif
    logType = (io->urlOpts & meSOCKOPT_IGN_CRT_ERR) ? meSOCKOPT_LOG_WARNING:meSOCKOPT_LOG_ERROR;
    if(io->urlOpts & logType)
        severityLbl = (io->urlOpts & meSOCKOPT_IGN_CRT_ERR) ? "Warning":"Error";
    else
        severityLbl = NULL;
    if((cert = OPENSSLFunc(SSL_get_peer_certificate)(io->conn->ssl)) == NULL)
    {
        if(severityLbl != NULL)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock %s: No certificate presented by %s",severityLbl,sniHost);
            ffSUrlLogger(io,logType,rbuff);
        }
        return (io->urlOpts & meSOCKOPT_IGN_CRT_ERR) ? 1:0;
    }

    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
    {
        char *subject = meSockGetRfc2253FormattedName(OPENSSLFunc(X509_get_subject_name)(cert));
        char *issuer = meSockGetRfc2253FormattedName(OPENSSLFunc(X509_get_issuer_name)(cert));
        snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock - Certificate:\n  subject: %s\n  issuer:  %s",
                 (subject == NULL) ? "N/A":subject,(issuer == NULL) ? "N/A":issuer);
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,rbuff);
        meNullFree(subject);
        meNullFree(issuer);
    }

    ret = 1;
    vresult = OPENSSLFunc(SSL_get_verify_result)(io->conn->ssl);
    if(vresult != X509_V_OK)
    {
        if(severityLbl != NULL)
        {
            char *dd, *issuer = meSockGetRfc2253FormattedName(OPENSSLFunc(X509_get_issuer_name)(cert));
            /* Try to print more user-friendly (and translated) messages for
               the frequent verification errors.  */
            switch (vresult)
            {
            case X509_V_ERR_UNABLE_TO_GET_ISSUER_CERT_LOCALLY:
                dd = "Unable to locally verify the issuer's authority";
                break;
            case X509_V_ERR_SELF_SIGNED_CERT_IN_CHAIN:
            case X509_V_ERR_DEPTH_ZERO_SELF_SIGNED_CERT:
                dd = "Self-signed certificate encountered";
                break;
            case X509_V_ERR_CERT_NOT_YET_VALID:
                dd = "Issued certificate not yet valid";
                break;
            case X509_V_ERR_CERT_HAS_EXPIRED:
                dd = "Issued certificate has expired";
                break;
            default:
                /* For the less frequent error strings, simply provide the OpenSSL error message. */
                if((dd = (char *) OPENSSLFunc(X509_verify_cert_error_string)(vresult)) == NULL)
                    dd = "Unknown";
            }
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock %s: Cannot verify %s's certificate, issued by %s:  %s",
                     severityLbl,sniHost,(issuer == NULL) ? "N/A":issuer,dd);
            meNullFree(issuer);
            ffSUrlLogger(io,logType,rbuff);
        }
        ret = 0;
        /* Fall through, so that the user is warned about *all* issues
           with the cert (important with --no-check-certificate.)  */
    }

    /* Check that HOST matches the common name in the certificate. The following remains to be
     * done:
     *
     * - When matching against common names, it should loop over all common names and choose the
     *   most specific one, i.e. the last one, not the first one, which the current code picks.
     *
     * - Ensure that ASN1 strings from the certificate are encoded as UTF-8 which can be
     *   meaningfully compared to HOST.
     */
    if((subjectAltNames = OPENSSLFunc(X509_get_ext_d2i)(cert,NID_subject_alt_name,NULL,NULL)) != NULL)
    {
        /* Test subject alternative names */
        /* Do we want to check for dNSNames or ipAddresses (see RFC 2818)?
         * Signal it by host_in_octet_string. */
        ASN1_OCTET_STRING *host_in_octet_string = OPENSSLFunc(a2i_IPADDRESS)(sniHost);

        int numaltnames = OPENSSLFunc(sk_GENERAL_NAME_num)(subjectAltNames);
        int ii;
        for(ii=0; ii<numaltnames; ii++)
        {
            const GENERAL_NAME *name = OPENSSLFunc(sk_GENERAL_NAME_value)(subjectAltNames,ii);
            if(name)
            {
                if(host_in_octet_string)
                {
                    if(name->type == GEN_IPADD)
                    {
                        /* Check for ipAddress */
                        /* TODO: Should we convert between IPv4-mapped IPv6 addresses and IPv4 addresses? */
                        alt_name_checked = 1;
                        if(!OPENSSLFunc(ASN1_STRING_cmp)(host_in_octet_string,name->d.iPAddress))
                            break;
                    }
                }
                else if(name->type == GEN_DNS)
                {
                    /* dNSName should be IA5String (i.e. ASCII), however who does trust CA? Convert
                     * it into UTF-8 for sure. */
                    unsigned char *name_in_utf8 = NULL;

                    /* Check for dNSName */
                    alt_name_checked = 1;

                    if(0 <= OPENSSLFunc(ASN1_STRING_to_UTF8)(&name_in_utf8, name->d.dNSName))
                    {
                        /* Compare and check for NULL attack in ASN1_STRING */
                        if(meSockPatternMatch((char *) name_in_utf8,sniHost) &&
                           (strlen((char *) name_in_utf8) == (size_t) OPENSSLFunc(ASN1_STRING_length)(name->d.dNSName)))
                        {
                            OPENSSLFunc(CRYPTO_free)(name_in_utf8,OPENSSL_FILE,OPENSSL_LINE);
                            break;
                        }
                        OPENSSLFunc(CRYPTO_free)(name_in_utf8,OPENSSL_FILE,OPENSSL_LINE);
                    }
                }
            }
        }
        OPENSSLFunc(sk_GENERAL_NAME_pop_free)(subjectAltNames,OPENSSLFunc(GENERAL_NAME_free));
        if(host_in_octet_string)
            OPENSSLFunc(ASN1_OCTET_STRING_free)(host_in_octet_string);

        if((alt_name_checked == 1) && (ii >= numaltnames))
        {
            if(severityLbl != NULL)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock %s: No certificate subject alternative name matches requested host name %s",severityLbl,sniHost);
                ffSUrlLogger(io,logType,rbuff);
            }
            ret = 0;
        }
    }

    if(alt_name_checked == 0)
    {
        /* Test commomName */
        X509_NAME *xname = OPENSSLFunc(X509_get_subject_name)(cert);
        common_name[0] = '\0';
        OPENSSLFunc(X509_NAME_get_text_by_NID)(xname,NID_commonName,common_name,sizeof(common_name));

        if(!meSockPatternMatch(common_name,sniHost))
        {
            if(severityLbl != NULL)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock %s: Certificate common name %s doesn't match requested host name %s",severityLbl,common_name,sniHost);
                ffSUrlLogger(io,logType,rbuff);
            }
            ret = 0;
        }
        else
        {
            /* We now determine the length of the ASN1 string. If it differs from common_name's
             * length, then there is a \0 before the string terminates. This can be an instance of a
             * null-prefix attack.
             *
             * https://www.blackhat.com/html/bh-usa-09/bh-usa-09-archives.html#Marlinspike
             */
            int ii=-1, jj;
            X509_NAME_ENTRY *xentry;
            ASN1_STRING *sdata;

            if(xname)
            {
                for (;;)
                {
                    jj = OPENSSLFunc(X509_NAME_get_index_by_NID)(xname, NID_commonName, ii);
                    if(jj == -1)
                        break;
                    ii = jj;
                }
            }

            xentry = OPENSSLFunc(X509_NAME_get_entry)(xname,ii);
            sdata = OPENSSLFunc(X509_NAME_ENTRY_get_data)(xentry);
            if(strlen(common_name) != (size_t) OPENSSLFunc(ASN1_STRING_length)(sdata))
            {
                if(severityLbl != NULL)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock %s: Certificate common name is invalid (contains a NUL character).\n  This may be an indication that the host is not who it claims to be\n  (that is, it is not the real %s).",severityLbl,sniHost);
                    ffSUrlLogger(io,logType,rbuff);
                }
                ret = 0;
            }
        }
    }

    if(ret && (io->urlOpts & meSOCKOPT_LOG_VERBOSE))
    {
        snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Verbose: X509 certificate successfully verified and matches host %s",sniHost);
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,rbuff);
    }
    OPENSSLFunc(X509_free)(cert);

    return (io->urlOpts & meSOCKOPT_IGN_CRT_ERR) ? 1:ret;
}
#endif

int
meSockSetup(meIo *io, meUShort flags)
{
    if(!meSockHasInit)
    {
        meUByte *ss;
        if(((ss = getUsrVar((meUByte *)"sock-send-timeout")) != errorm) && (*ss != '\0'))
            timeoutSnd = meAtoi(ss) * MESOCK_TIMEO_MULT;
        if(((ss = getUsrVar((meUByte *)"sock-recv-timeout")) != errorm) && (*ss != '\0'))
            timeoutRcv = meAtoi(ss) * MESOCK_TIMEO_MULT;
#ifdef _WIN32
        {
            WSADATA wsaData;
#ifdef _WINSOCK2
            if(WSAStartup(MAKEWORD(2,2),&wsaData))
#else
            if(WSAStartup(MAKEWORD(1,1),&wsaData))
#endif
            {
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: WSAStartup failed");
                return -1;
            }
        }
#endif
        meSockHasInit = 1;
    }
#if MEOPT_OPENSSL
    if((flags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL)) && (meSockCtx == NULL))
    {
        int rr;
        if(meSockHasInit & 2)
            return -1;
        meSockHasInit |= 3;
        rr = meSockInit(io,ffbuf);
        meSockHasInit &= ~2;
        if(rr < 0)
            return -1;
    }
#endif
    return 0;
}


#ifdef _WIN32
#define meSocketWouldBlock(e)  ((e) == WSAEWOULDBLOCK)
#define meSocketInterrupted(e) ((e) == WSAEINTR)
#define meSocketInProgress(e)  ((e) == WSAEWOULDBLOCK)
#else
#define meSocketWouldBlock(e)  (((e) == EAGAIN) || ((e) == EWOULDBLOCK))
#define meSocketInterrupted(e) ((e) == EINTR)
#define meSocketInProgress(e)  (((e) == EINPROGRESS) || ((e) == EINTR))
#endif

static int
meSockSetNonBlock(meSOCKET sck)
{
#ifdef _WIN32
    u_long on=1;
    return (ioctlsocket(sck,FIONBIO,&on) == 0) ? 0:-1;
#else
    int ff;
    return (((ff = fcntl(sck,F_GETFL,0)) >= 0) && (fcntl(sck,F_SETFL,ff|O_NONBLOCK) >= 0)) ? 0:-1;
#endif
}

/* The deadline for a wait in the direction want, from the send or recv timeout, 0 if there is no limit */
static meTime
meSockDeadline(meInt want)
{
    meInt to=((want == meSOCKRET_WANT_WRITE) ? timeoutSnd:timeoutRcv) * (1000/MESOCK_TIMEO_MULT);
    return (to > 0) ? meTimeOffsetNow()+to:0;
}

/* Waits until deadline (0 for no limit, -1 to poll) for sck to be readable, or writable if wr. Returns 1 when ready, 0 on
 * timeout, -1 on error. A failed connect is only reported in the except set on Windows, on UNIX that is out of band data so is
 * not used. */
static int
meSockWait(meSOCKET sck, int wr, meTime deadline)
{
    fd_set fds;
#ifdef _WIN32
    fd_set efds;
#endif
    struct timeval tv, *tvp=NULL;
    meTime now;
    int ret;
    
    for(;;)
    {
        if(deadline > 0)
        {
            if((now = meTimeOffsetNow()) >= deadline)
                return 0;
            tv.tv_sec = (long) ((deadline-now)/1000);
            tv.tv_usec = (long) (((deadline-now)%1000)*1000);
            tvp = &tv;
        }
        else if(deadline < 0)
        {
            tv.tv_sec = tv.tv_usec = 0;
            tvp = &tv;
        }
        FD_ZERO(&fds);
        FD_SET(sck,&fds);
#ifdef _WIN32
        FD_ZERO(&efds);
        if(wr)
            FD_SET(sck,&efds);
        ret = select((int) sck+1,(wr) ? NULL:&fds,(wr) ? &fds:NULL,&efds,tvp);
#else
        ret = select((int) sck+1,(wr) ? NULL:&fds,(wr) ? &fds:NULL,NULL,tvp);
#endif
        if(ret > 0)
            return 1;
        if((ret < 0) && !meSocketInterrupted(meSocketGetError()))
            return -1;
        if((ret == 0) && (deadline < 0))
            return 0;
    }
}

static void
meSockTimeoutLog(meIo *io, meInt want)
{
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        meUByte buff[meSOCK_BUFF_SIZE];
        int wr=(want == meSOCKRET_WANT_WRITE);
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Timed out waiting to %s after %ds",(wr) ? "write":"read",
                 ((wr) ? timeoutSnd:timeoutRcv)/MESOCK_TIMEO_MULT);
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
    }
}

/* Waits until deadline for the direction a primitive returned (want). Returns 1 to retry or -1 with *err set */
static int
meSockWaitFor(meIo *io, meSOCKET sck, meInt want, meTime deadline, int *err)
{
    int ret;
    
    if((ret = meSockWait(sck,(want == meSOCKRET_WANT_WRITE),deadline)) > 0)
        return 1;
    if(ret < 0)
        *err = meSocketGetError();
    else
    {
        *err = 0;
        meSockTimeoutLog(io,want);
    }
    return -1;
}

/* Reads from the socket without waiting. Returns the count, 0 at the end, a meSOCKRET_WANT_* or -1 on error, *err is set when
 * not a count */
static meInt
meSockRecvRaw(meIo *io, meUByte *buff, meInt len, int *err)
{
    meConnect *cn=io->conn;
    meInt ret;
#if MEOPT_OPENSSL
    if(cn->urlFlags & meSOCKFLG_USE_SSL)
    {
        if((ret = OPENSSLFunc(SSL_read)(cn->ssl,buff,len)) > 0)
            return ret;
        switch(*err = OPENSSLFunc(SSL_get_error)(cn->ssl,ret))
        {
        case SSL_ERROR_WANT_READ:
            return meSOCKRET_WANT_READ;
        case SSL_ERROR_WANT_WRITE:
            return meSOCKRET_WANT_WRITE;
        case SSL_ERROR_ZERO_RETURN:
            return 0;
        case SSL_ERROR_SYSCALL:
        case SSL_ERROR_SSL:
            cn->urlFlags &= ~meSOCKFLG_SHUTDOWN;
        }
        return -1;
    }
#endif
    for(;;)
    {
        if((ret = meSocketRead(cn->sck,(char *) buff,len,0)) >= 0)
        {
            *err = 0;
            return ret;
        }
        if(!meSocketInterrupted(*err = meSocketGetError()))
            return (meSocketWouldBlock(*err)) ? meSOCKRET_WANT_READ:-1;
    }
}

/* As meSockRecvRaw but first returns what is left in the read buffer */
static meInt
meSockRecv(meIo *io, meUByte *buff, meInt len, int *err)
{
    meConnect *cn=io->conn;
    meInt ll;
    if((ll = cn->rbufLen - cn->rbufPos) > 0)
    {
        if(ll > len)
            ll = len;
        memcpy(buff,cn->rbuf+cn->rbufPos,ll);
        cn->rbufPos += ll;
        return ll;
    }
    return meSockRecvRaw(io,buff,len,err);
}

/* Writes without waiting, as meSockRecvRaw. After a want SSL requires the retry to pass the same buffer and length */
static meInt
meSockSend(meIo *io, meUByte *buff, meInt len, int *err)
{
    meConnect *cn=io->conn;
    meInt ret;
#if MEOPT_OPENSSL
    if(cn->urlFlags & meSOCKFLG_USE_SSL)
    {
        if((ret = OPENSSLFunc(SSL_write)(cn->ssl,buff,len)) > 0)
            return ret;
        switch(*err = OPENSSLFunc(SSL_get_error)(cn->ssl,ret))
        {
        case SSL_ERROR_WANT_READ:
            return meSOCKRET_WANT_READ;
        case SSL_ERROR_WANT_WRITE:
            return meSOCKRET_WANT_WRITE;
        case SSL_ERROR_SYSCALL:
        case SSL_ERROR_SSL:
            cn->urlFlags &= ~meSOCKFLG_SHUTDOWN;
        }
        return -1;
    }
#endif
    for(;;)
    {
        if((ret = meSocketWrite(cn->sck,(char *) buff,len,0)) > 0)
            return ret;
        if(ret == 0)
        {
            *err = 0;
            return -1;
        }
        if(!meSocketInterrupted(*err = meSocketGetError()))
            return (meSocketWouldBlock(*err)) ? meSOCKRET_WANT_WRITE:-1;
    }
}

/* Sync read, waits on a non-blocking connection. A blocking one (ftp, dict) would block only on its SO_RCVTIMEO, an error */
static meInt
meSockRecvWait(meIo *io, meUByte *buff, meInt len, int *err)
{
    meInt ret;
    while(((ret = meSockRecv(io,buff,len,err)) < -1) && (io->conn->urlFlags & meSOCKFLG_NONBLOCK))
        if(meSockWaitFor(io,io->conn->sck,ret,meSockDeadline(ret),err) < 0)
            return -1;
    return (ret < -1) ? -1:ret;
}

static int
meSockReadLine(meIo *io, meUByte *buff)
{
    meUByte *dd=buff, cc;
    meInt ret;
    int err;
    for(;;)
    {
        if((ret = meSockRecvWait(io,dd,1,&err)) <= 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read line - %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
#if MEOPT_OPENSSL
            if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
                meSockGetSSLErrors(io,buff);
#endif
            io->conn->urlFlags |= meSOCKFLG_CLOSE;
            return -1;
        }
        if((cc=*dd) == '\n')
            break;
        if(cc != '\r')
            dd++;
    }
    *dd = '\0';
    return 1;
}


#define meSOCK_POOL_MAX 8

static meConnect *meSockPool=NULL;

static const char *meSockCloseWhy="";

/* Logs a connection event with the time of day and socket, so reuse and the idle timeouts can be checked in the console */
static void
meSockLogConnect(meIo *io, const char *what, const char *extra)
{
    meConnect *cn=io->conn;
    meUByte buff[meSOCK_BUFF_SIZE];
    struct meTimeval tp;
    struct tm *tm;
    time_t tt;
    const char *tn;
    meSOCKET sck;
    meInt port;
    
    if(!(io->urlOpts & meSOCKOPT_LOG_STATUS))
        return;
    port = cn->urlPrt;
    sck = cn->sck;
    if(cn->urlFlags & meSOCKFLG_DICT)
        tn = "dict";
    else if(cn->urlFlags & meSOCKFLG_CTRL_INUSE)
    {
        tn = (cn->urlFlags & meSOCKFLG_USE_SSL) ? "ftps":"ftp";
        sck = cn->ctrlSck;
    }
    else
    {
        tn = (cn->urlFlags & meSOCKFLG_USE_SSL) ? "https":"http";
        if(port == 0)
            port = (cn->urlFlags & meSOCKFLG_USE_SSL) ? 443:80;
    }
    gettimeofday(&tp,NULL);
    tt = (time_t) tp.tv_sec;
    if((tm = localtime(&tt)) != NULL)
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"%02d:%02d:%02d.%03d %s %s connection to %s:%d, socket %u%s",tm->tm_hour,tm->tm_min,tm->tm_sec,
                 (int) (tp.tv_usec/1000),what,tn,cn->urlHst,port,(unsigned int) sck,extra);
    else
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"%s %s connection to %s:%d, socket %u%s",what,tn,cn->urlHst,port,(unsigned int) sck,extra);
    ffSUrlLogger(io,meSOCKOPT_LOG_STATUS,buff);
}

/* Sets the socket timer for the first pooled connection to expire or ipipe-find-file deadline */
void
meSockConnectTimer(void)
{
    meConnect *cn;
    meTime now, nxt;
    
#if MEOPT_IPIPES
    nxt = ffUrlIpipeNext();
#else
    nxt = 0;
#endif
    for(cn=meSockPool ; cn != NULL ; cn=cn->next)
        if((nxt == 0) || (cn->expire < nxt))
            nxt = cn->expire;
    if(nxt != 0)
    {
        now = meTimeOffsetNow();
        if(nxt < now+TIMER_MIN)
            nxt = now+TIMER_MIN;
        /* called after every load step, an alarm already due by nxt, or fired and not yet handled, must stand or a load
         * stepped more often than TIMER_MIN would push it back for ever */
        if(!isTimerExpired(SOCKET_TIMER_ID) && (!isTimerSet(SOCKET_TIMER_ID) || (meTimerTime[SOCKET_TIMER_ID] > nxt)))
            timerSet(SOCKET_TIMER_ID,0,(meInt) (nxt-now));
    }
}

static void
meSockConnectFree(meConnect *cn, const char *why)
{
    meIo tio;
    memset(&tio,0,sizeof(meIo));
    tio.urlOpts = cn->logOpts;
    tio.conn = cn;
    meSockCloseWhy = why;
    ffCloseSockets(&tio,1);
    meSockCloseWhy = "";
    meFree(cn);
}

static int
meSockConnectMatch(meConnect *cn, meUShort flags, meUByte *host, meInt port, meUByte *user)
{
    if((cn->urlFlags == 0) || ((cn->urlFlags | flags) & meSOCKFLG_DICT) || (cn->urlPrt != port) ||
       ((cn->urlFlags ^ flags) & meSOCKFLG_CTRL_INUSE) || strcmp((char *) cn->urlHst,(char *) host) ||
       strcmp((char *) cn->urlUsr,((user == NULL) ? "":(char *) user)))
        return 0;
    /* as before pooling, an ftpe request does not compare SSL as the upgrade may have been refused */
    return (((flags & (meSOCKFLG_CTRL_INUSE|meSOCKFLG_EXPLICIT_SSL)) == (meSOCKFLG_CTRL_INUSE|meSOCKFLG_EXPLICIT_SSL)) ||
            (((cn->urlFlags ^ flags) & meSOCKFLG_USE_SSL) == 0));
}

/* Gives io a connection for the request, its current one if it matches, else one from the pool or a new unconnected one.
 * flags must hold meSOCKFLG_CTRL_INUSE for ftp, meSOCKFLG_DICT for dict and the request's SSL flags. */
static int
meSockConnectGet(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *user)
{
    meConnect *cn, **pp;
    
    if(io->conn != NULL)
    {
        if(meSockConnectMatch(io->conn,flags,host,port,user))
            return 0;
        meSockConnectPark(io);
    }
    pp = &meSockPool;
    while((cn = *pp) != NULL)
    {
        if(meSockConnectMatch(cn,flags,host,port,user))
        {
            *pp = cn->next;
            cn->next = NULL;
            if(io->conn != NULL)
                meFree(io->conn);
            io->conn = cn;
            return 0;
        }
        pp = &cn->next;
    }
    if(io->conn == NULL)
    {
        if((cn = meMalloc(sizeof(meConnect))) == NULL)
            return -1;
        memset(cn,0,sizeof(meConnect));
        cn->sck = meBadSocket;
        cn->ctrlSck = meBadSocket;
        io->conn = cn;
    }
    return 0;
}

/* Moves io's idle connection to the pool, or closes it if it cannot be reused */
void
meSockConnectPark(meIo *io)
{
    meConnect *cn=io->conn, *pc;
    int ii;
    
    if(!meSockIsInUse(io))
        return;
    if((cn->urlFlags & meSOCKFLG_DICT) ||
       ((cn->urlFlags & meSOCKFLG_CTRL_INUSE) ? ((cn->urlFlags & meSOCKFLG_INUSE) || (cn->ctrlSck == meBadSocket)):
        ((cn->urlFlags & meSOCKFLG_CLOSE) || (cn->sck == meBadSocket) || (cn->urlLen < 0) || (cn->rbufPos < cn->rbufLen))))
    {
        meSockClose(io,1);
        return;
    }
#if (defined _WINSOCK2) && MEOPT_IPIPES
    /* an ipipe-find-file load's event select, its next user may be a sync read */
    if(cn->sck != meBadSocket)
        WSAEventSelect(cn->sck,NULL,0);
#endif
    cn->logOpts = io->urlOpts;
    cn->expire = meTimeOffsetNow() + cn->timeout;
    cn->next = meSockPool;
    meSockPool = cn;
    ii = 1;
    while((pc = cn->next) != NULL)
    {
        if(++ii > meSOCK_POOL_MAX)
        {
            cn->next = NULL;
            do {
                cn = pc->next;
                meSockConnectFree(pc,", pool full");
            } while((pc = cn) != NULL);
            ii = meSOCK_POOL_MAX;
            break;
        }
        cn = pc;
    }
    if(io->urlOpts & meSOCKOPT_LOG_STATUS)
    {
        char extra[64];
        cn = io->conn;
        snprintf(extra,sizeof(extra),", idle timeout %d.%03ds, %d pooled",cn->timeout/1000,cn->timeout%1000,ii);
        meSockLogConnect(io,"Pooling",extra);
    }
    io->conn = NULL;
    meSockConnectTimer();
}

void
meSockConnectAdjust(meTime mstim)
{
    meConnect *cn;
    
    for(cn=meSockPool ; cn != NULL ; cn=cn->next)
        cn->expire = (mstim >= cn->expire) ? 0:(cn->expire - mstim);
}

/* Closes the pooled connections which have been idle for their timeout, or all of them */
void
meSockConnectExpire(int all)
{
    meConnect *cn, **pp;
    meTime now=meTimeOffsetNow();
    
    pp = &meSockPool;
    while((cn = *pp) != NULL)
    {
        /* as the timer can go off up to TIMER_MIN early */
        if(all || (cn->expire <= now+TIMER_MIN))
        {
            *pp = cn->next;
            meSockConnectFree(cn,(all) ? ", exit":", idle timeout");
        }
        else
            pp = &cn->next;
    }
    meSockConnectTimer();
}


/* Chunked body decoder states, meConnect.chkState */
#define meCHK_SIZE  1                           /* chunk size, chkLen the value or -1 before a digit */
#define meCHK_EXT   2                           /* chunk extension, up to the end of the size line */
#define meCHK_DATA  3                           /* chunk data, chkLen bytes left */
#define meCHK_CR    4                           /* the CR LF after the chunk data */
#define meCHK_LF    5
#define meCHK_TRAIL 6                           /* trailer lines after the last chunk, chkLen the line length */
#define meCHK_DONE  7

#define meSOCK_RBUF_SIZE 4096                   /* initial read buffer, doubled for a longer header line */
#define meSOCK_RBUF_MAX  65536

/* An http request, it owns copies of its strings and post data and its own send buffer so it can be stepped from the main loop
 * while ffbuf and the caller's buffers are used for other things */
/* A piece of a request body, in memory or a file read in blocks when sent */
typedef struct {
    meUByte  *data;                             /* a memory piece's bytes, NULL for a file */
    meUByte  *fname;                            /* a file piece's file name */
    meInt     len;                              /* bytes sent */
    meInt     size;                             /* a file's size when the request was made, len plus a stripped line end */
} meSockPiece;

struct meSockHttpReq {
    meUByte  *host;
    meUByte  *user;
    meUByte  *pass;
    meUByte  *file;
    meUByte  *hdr;
    meSockPiece *pcs;                           /* the body, pcCount pieces of bodyLen bytes in all */
    meUByte  *cookie;                           /* the Cookie header's value, NULL if none */
    FILE     *pfp;
    meUByte  *sndBase;                          /* the send buffer of sndSize bytes */
    meUByte  *sndBuf;                           /* what is being sent */
    meTime    deadline;                         /* when a wait for the socket times out, 0 for never */
    meInt     port;
    meInt     pcCount;
    meInt     pcCur;                            /* the piece being copied to sndBase and the bytes done */
    meInt     pcPos;
    meInt     bodyLen;
    meInt     sndSize;
    meInt     sndPos;
    meInt     sndLen;
    int       status;                           /* HTTP status, 1 if none or 0 for a redirect, the location is in rbuff */
    meUShort  flags;
    meUByte   state;
    meUByte   kept;                             /* sent on a kept connection, which the server may have closed */
    meUByte   body;                             /* the first write, the header, has been sent */
    meUByte   head;                             /* a HEAD request, the response has no body */
    meUByte   hasBody;                          /* a POST unless the header gives the method */
    meUByte   noRetry;                          /* form data is not sent again, the server may have acted on it */
    meUByte   ctype[80];                        /* the body's Content-Type, "" for the one in hdr */
#if MEOPT_OPENSSL
    meUByte   sni[meSOCK_HOST_SIZE];
#endif
    meUByte   rbuff[meSOCK_BUFF_SIZE];          /* messages, and a redirect's location */
};

/* Logs the failure of the current state given the failed call's ret and err, closes the connection and returns the error code */
static int
meSockHttpFail(meIo *io, meSockHttpReq *req, meInt ret, int err)
{
    int rr;
    if(req->state == meSOCKST_CONNECT)
    {
        rr = -16;
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect socket - error %d",err);
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
        }
    }
    else
    {
        if(req->state == meSOCKST_TLS)
            rr = -17;
        else if(req->state == meSOCKST_HEADER)
            rr = -25;
        else
            rr = -20;
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            if(rr == -17)
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect SSL - error %d,%d",ret,err);
            else if(rr == -25)
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read response header - %d,%d",ret,err);
            else
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: %s write error %d,%d",
                         (!req->body) ? "HTTP header":"Request body",ret,err);
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
        }
#if MEOPT_OPENSSL
        if(req->flags & meSOCKFLG_USE_SSL)
            meSockGetSSLErrors(io,req->rbuff);
#endif
    }
    if(req->pfp != NULL)
    {
        fclose(req->pfp);
        req->pfp = NULL;
    }
    meSockClose(io,1);
    if(rr == -25)
        io->conn->urlLen = 0;
    return rr;
}

/* Copies the body from the current piece to sndBase from ss, up to the end of the buffer or the body. A file piece is opened
 * when reached and must still be the size it was when the request was made. Returns the end or NULL on an error, logged */
static meUByte *
meSockHttpFill(meIo *io, meSockHttpReq *req, meUByte *ss)
{
    meUByte *se=req->sndBase+req->sndSize, bb[4];
    meSockPiece *pc;
    meInt ll;
    
    while((ss < se) && (req->pcCur < req->pcCount))
    {
        pc = req->pcs + req->pcCur;
        if((ll = pc->len - req->pcPos) > (se-ss))
            ll = (meInt) (se-ss);
        if(pc->data != NULL)
            memcpy(ss,pc->data+req->pcPos,ll);
        else
        {
            if((req->pfp == NULL) && ((req->pfp = fopen((char *) pc->fname,"rb")) == NULL))
                goto fill_error;
            if((ll > 0) && (fread(ss,1,ll,req->pfp) != (size_t) ll))
                goto fill_error;
        }
        ss += ll;
        if((req->pcPos += ll) == pc->len)
        {
            if(pc->data == NULL)
            {
                /* skip a stripped line end, then the file must end */
                if(((ll = pc->size - pc->len) > 0) && (fread(bb,1,ll,req->pfp) != (size_t) ll))
                    goto fill_error;
                if(fgetc(req->pfp) != EOF)
                    goto fill_error;
                fclose(req->pfp);
                req->pfp = NULL;
            }
            req->pcCur++;
            req->pcPos = 0;
        }
    }
    return ss;
fill_error:
    if(req->pfp != NULL)
    {
        fclose(req->pfp);
        req->pfp = NULL;
    }
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read post file, or it has changed size [%s]",
                 req->pcs[req->pcCur].fname);
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
    }
    return NULL;
}

/* Builds the request in sndBuf with as much of the body as fits, so a small upload is a single write */
static int
meSockHttpRequest(meIo *io, meSockHttpReq *req)
{
    meUByte *ss, *hdr=req->hdr, *rbuff=req->rbuff;
    meInt ll;
    
    if(io->urlOpts & meSOCKOPT_LOG_STATUS)
    {
        memcpy(rbuff,"Connected - downloading ",24);
        ll = (meInt) strlen((char *) req->file);
        if(ll > 132)
            ll = 132;
        memcpy(rbuff+24,req->file,ll);
        strcpy((char *) (rbuff+24+ll),"...");
        ffSUrlLogger(io,meSOCKOPT_LOG_STATUS,rbuff);
    }
    req->body = 0;
    req->pcCur = req->pcPos = 0;
    ss = req->sndBuf = req->sndBase;
    req->head = 0;
    if((hdr != NULL) && (hdr[0] == ':'))
    {
        meUByte cc;
        while(((cc=*++hdr) != '\0') && (cc != ':'))
            *ss++ = cc;
        if(cc != '\0')
            hdr++;
        req->head = (((ss-req->sndBuf) == 4) && !meStrnicmp(req->sndBuf,(meUByte *) "HEAD",4));
        *ss++ = ' ';
    }
    else if(req->hasBody)
    {
        /* send POST message to http */
        strcpy((char *) ss,"POST ");
        ss += 5;
    }
    else
    {
        /* send GET message to http */
        strcpy((char *) ss,"GET ");
        ss += 4;
    }
    strcpy((char *) ss,(char *) req->file);
    ss += strlen((char *) ss);
    strcpy((char *) ss," HTTP/1.1\r\nHost: ");
    ss += 17;
    strcpy((char *) ss,(char *) req->host);
    ss += strlen((char *) ss);
    if(req->port)
        ss += sprintf((char *) ss,":%d",req->port);
    if(io->conn->urlFlags & meSOCKFLG_CLOSE)
    {
        strcpy((char *) ss,"\r\nConnection: close");
        ss += 19;
    }
    else
    {
        strcpy((char *) ss,"\r\nConnection: keep-alive");
        ss += 24;
    }
    if(req->user != NULL)
    {
        /* password supplied, encode */
        strcpy((char *) ss,"\r\nAuthorization: Basic ");
        ss += 23;
        snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"%s:%s",req->user,req->pass);
        ss = strBase64Encode(ss,rbuff);
        strncpy((char *) io->conn->urlUsr,(char *) req->user,meSOCK_USER_SIZE-1);
        io->conn->urlUsr[meSOCK_USER_SIZE-1] = '\0';
    }
    if(req->hasBody)
    {
        if(req->ctype[0] != '\0')
            ss += sprintf((char *) ss,"\r\nContent-Type: %s",req->ctype);
        ss += sprintf((char *) ss,"\r\nContent-Length: %d",req->bodyLen);
    }
    if(req->cookie != NULL)
    {
        strcpy((char *) ss,"\r\nCookie: ");
        ss += 10;
        strcpy((char *) ss,(char *) req->cookie);
        ss += strlen((char *) ss);
    }
    if((hdr != NULL) && (hdr[0] != '\0'))
        ss += sprintf((char *) ss,"\r\n%s",hdr);
    if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
    {
        ss[0] = '\n';
        ss[1] = '\0';
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "HTTP Request header:");
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,req->sndBuf);
    }
    strcpy((char *) ss,"\r\n\r\n");
    ss += 4;
    if((ss = meSockHttpFill(io,req,ss)) == NULL)
    {
        meSockClose(io,1);
        return -22;
    }
    req->sndPos = 0;
    req->sndLen = (meInt) (ss-req->sndBuf);
    req->state = meSOCKST_SEND;
    return 0;
}

/* The cookie jar is /cookies/<domain>[/<path segment>...]/<name> = "<DDDD><flags>:<value>", DDDD the hex day since 1970 the
 * cookie expires at the end of (0000 when the session ends), flags s (Secure) and h (host-only). The cookies of a path are
 * its node's children with a value, so the nesting gives the path segment matching */
#define meCOOKIE_LEVEL_MAX 128
#define meCOOKIE_EXPIRED_MAX 16
#define meCOOKIE_SECURE    0x01
#define meCOOKIE_HOSTONLY  0x02

#define meCookieIsDigit(cc) (((cc) >= '0') && ((cc) <= '9'))
#define meCookieDateDelim(cc) (((cc) == 0x09) || (((cc) >= 0x20) && ((cc) <= 0x2f)) || (((cc) >= 0x3b) && ((cc) <= 0x40)) || \
                               (((cc) >= 0x5b) && ((cc) <= 0x60)) || (((cc) >= 0x7b) && ((cc) <= 0x7e)))

static meUByte meCookieRoot[]="cookies";

/* Days since 1970 of a Gregorian date, H. Hinnant's days_from_civil for a year from 0 */
static meInt
meCookieDays(int yy, int mm, int dd)
{
    int era, yoe, doy;
    yy -= (mm <= 2);
    era = yy / 400;
    yoe = yy - era * 400;
    doy = (153 * (mm + ((mm > 2) ? -3:9)) + 2) / 5 + dd - 1;
    return era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
}

/* The day since 1970 now, the seconds into it in *secs */
static meInt
meCookieToday(meInt *secs)
{
    time_t tt=time(NULL);
    if(secs != NULL)
        *secs = (meInt) (tt % 86400);
    return (meInt) (tt / 86400);
}

/* Reads mn to mx digits at *pp before end, not followed by another, into *val */
static int
meCookieDigits(meUByte **pp, meUByte *end, int mn, int mx, int *val)
{
    meUByte *ss=*pp;
    int vv=0, ll=0;
    while((ss < end) && meCookieIsDigit(*ss) && (ll < mx))
    {
        vv = (vv * 10) + (*ss++ - '0');
        ll++;
    }
    if((ll < mn) || ((ss < end) && meCookieIsDigit(*ss)))
        return 0;
    *pp = ss;
    *val = vv;
    return 1;
}

/* Parses an Expires date as RFC 6265 5.1.1 into the day since 1970 and the seconds into it, returns 0 if invalid */
static int
meCookieDate(meUByte *ss, meInt *days, meInt *secs)
{
    static char months[]="janfebmaraprmayjunjulaugsepoctnovdec";
    meUByte *tk, *pp, cc;
    int hh=-1, mi=0, se=0, dd=-1, mm=-1, yy=-1, ii, vv;
    
    for(;;)
    {
        while(((cc=*ss) != '\0') && meCookieDateDelim(cc))
            ss++;
        if(cc == '\0')
            break;
        tk = ss;
        while(((cc=*ss) != '\0') && !meCookieDateDelim(cc))
            ss++;
        /* only the time may be followed by other chars, e.g. 08:49:37GMT */
        pp = tk;
        if((hh < 0) && meCookieDigits(&pp,ss,1,2,&vv) && (pp < ss) && (*pp++ == ':') && meCookieDigits(&pp,ss,1,2,&mi) &&
           (pp < ss) && (*pp++ == ':') && meCookieDigits(&pp,ss,1,2,&se))
            hh = vv;
        else if((dd < 0) && ((pp=tk),meCookieDigits(&pp,ss,1,2,&vv)) && (pp == ss))
            dd = vv;
        else if((mm < 0) && ((ss-tk) >= 3))
        {
            for(ii=0 ; ii<36 ; ii+=3)
                if(((tk[0]|0x20) == months[ii]) && ((tk[1]|0x20) == months[ii+1]) && ((tk[2]|0x20) == months[ii+2]))
                    break;
            if(ii < 36)
                mm = (ii/3) + 1;
            else if((yy < 0) && ((pp=tk),meCookieDigits(&pp,ss,2,4,&vv)) && (pp == ss))
                yy = vv;
        }
        else if((yy < 0) && ((pp=tk),meCookieDigits(&pp,ss,2,4,&vv)) && (pp == ss))
            yy = vv;
    }
    if((yy >= 0) && (yy < 70))
        yy += 2000;
    else if((yy >= 70) && (yy < 100))
        yy += 1900;
    if((hh < 0) || (hh > 23) || (mi > 59) || (se > 59) || (dd < 1) || (dd > 31) || (mm < 0) || (yy < 1601))
        return 0;
    *days = meCookieDays(yy,mm,dd);
    *secs = (hh * 3600) + (mi * 60) + se;
    return 1;
}

/* Lowercases host into buff, returns its length */
static int
meCookieHost(meUByte *host, meUByte *buff)
{
    meUByte cc;
    int ll=0;
    while(((cc=host[ll]) != '\0') && (ll < meSOCK_HOST_SIZE-1))
        buff[ll++] = ((cc >= 'A') && (cc <= 'Z')) ? (cc | 0x20):cc;
    buff[ll] = '\0';
    return ll;
}

static int
meCookieIsIp(meUByte *host)
{
    meUByte cc;
    if(strchr((char *) host,':') != NULL)
        return 1;
    while((cc=*host++) != '\0')
        if(!meCookieIsDigit(cc) && (cc != '.'))
            return 0;
    return 1;
}

/* Checks a cookie's lowercase domain dom against host hst of length hl, dom is set to hst when empty. Returns -1 to reject
 * it, or 1 if host-only */
static int
meCookieDomain(meUByte *hst, int hl, meUByte *dom)
{
    int dl;
    if(dom[0] == '\0')
    {
        strcpy((char *) dom,(char *) hst);
        return 1;
    }
    if(!strcmp((char *) dom,(char *) hst))
        return (strchr((char *) dom,'.') == NULL);
    if(meCookieIsIp(hst) || ((dl = (int) strlen((char *) dom)) >= hl) || (hst[hl-dl-1] != '.') ||
       strcmp((char *) (hst+hl-dl),(char *) dom) || (strchr((char *) dom,'.') == NULL))
        return -1;
    return 0;
}

/* Splits jar value vv into the expiry day and flags, returns the cookie's value or NULL if vv is not a cookie */
static meUByte *
meCookieValue(meUByte *vv, meInt *day, int *flags)
{
    meUByte cc;
    int ii, dd=0;
    for(ii=0 ; ii<4 ; ii++)
    {
        cc = vv[ii];
        if(meCookieIsDigit(cc))
            dd = (dd << 4) + cc - '0';
        else if(((cc |= 0x20) >= 'a') && (cc <= 'f'))
            dd = (dd << 4) + cc - 'a' + 10;
        else
            return NULL;
    }
    vv += 4;
    *flags = 0;
    while((cc=*vv++) != ':')
    {
        if(cc == '\0')
            return NULL;
        if(cc == 's')
            *flags |= meCOOKIE_SECURE;
        else if(cc == 'h')
            *flags |= meCOOKIE_HOSTONLY;
    }
    *day = dd;
    return vv;
}

/* Removes cookie np from jar, and the path and domain nodes this leaves empty */
static void
meCookieDelete(meRegNode *jar, meRegNode *np)
{
    meRegNode *pp;
    if(regGetChild(np) != NULL)
    {
        regSet(np,NULL,NULL);
        return;
    }
    for(;;)
    {
        pp = np->parent;
        regDelete(np);
        if((pp == jar) || (regGetValue(pp) != NULL) || (regGetChild(pp) != NULL))
            break;
        np = pp;
    }
}

/* The Cookie header's value for a request to host and file as a malloced string, NULL if none. The cookies of longer paths
 * come first, expired ones are removed */
static meUByte *
meCookieGet(meUByte *host, meUByte *file, int secure)
{
    meRegNode *jar, *np, *cn, *lvl[meCOOKIE_LEVEL_MAX], *expd[meCOOKIE_EXPIRED_MAX];
    meUByte hst[meSOCK_HOST_SIZE], seg[meBUF_SIZE_MAX], exact[meCOOKIE_LEVEL_MAX], dep[meCOOKIE_LEVEL_MAX];
    meUByte *dm, *ss, *vv, *buff=NULL, *nb, cc;
    meInt day, today;
    int nl=0, ne=0, ii, dd, maxd=0, len=0, size=0, nlen, vlen, flags, isIp;
    
    if((jar = regFind(NULL,meCookieRoot)) == NULL)
        return NULL;
    meCookieHost(host,hst);
    isIp = meCookieIsIp(hst);
    today = meCookieToday(NULL);
    /* the host then each parent domain, not a top-level one */
    dm = hst;
    for(;;)
    {
        if((np = regFind(jar,dm)) != NULL)
        {
            dd = 0;
            ss = file;
            while(nl < meCOOKIE_LEVEL_MAX)
            {
                lvl[nl] = np;
                exact[nl] = (dm == hst);
                dep[nl++] = (meUByte) dd;
                if(dd > maxd)
                    maxd = dd;
                while(*ss == '/')
                    ss++;
                if(((cc=*ss) == '\0') || (cc == '?') || (cc == '#'))
                    break;
                ii = 0;
                while(((cc=*ss) != '\0') && (cc != '/') && (cc != '?') && (cc != '#'))
                {
                    if(ii < meBUF_SIZE_MAX-1)
                        seg[ii++] = cc;
                    ss++;
                }
                seg[ii] = '\0';
                if((np = regFind(np,seg)) == NULL)
                    break;
                dd++;
            }
        }
        if(isIp || ((dm = (meUByte *) strchr((char *) dm,'.')) == NULL) || (strchr((char *) ++dm,'.') == NULL))
            break;
    }
    for(dd=maxd ; dd>=0 ; dd--)
    {
        for(ii=0 ; ii<nl ; ii++)
        {
            if(dep[ii] != dd)
                continue;
            for(cn=regGetChild(lvl[ii]) ; cn != NULL ; cn=regGetNext(cn))
            {
                if((regGetValue(cn) == NULL) || ((vv = meCookieValue(regGetValue(cn),&day,&flags)) == NULL))
                    continue;
                if((day != 0) && (day < today))
                {
                    if(ne < meCOOKIE_EXPIRED_MAX)
                        expd[ne++] = cn;
                    continue;
                }
                if(((flags & meCOOKIE_SECURE) && !secure) || ((flags & meCOOKIE_HOSTONLY) && !exact[ii]) ||
                   (strpbrk((char *) vv,"\r\n") != NULL) || (strpbrk((char *) regGetName(cn),"\r\n") != NULL))
                    continue;
                nlen = (int) strlen((char *) regGetName(cn));
                vlen = (int) strlen((char *) vv);
                if((len + nlen + vlen + 4) > size)
                {
                    size = len + nlen + vlen + 256;
                    if((nb = meRealloc(buff,size)) == NULL)
                    {
                        meNullFree(buff);
                        return NULL;
                    }
                    buff = nb;
                }
                if(len)
                {
                    buff[len++] = ';';
                    buff[len++] = ' ';
                }
                memcpy(buff+len,regGetName(cn),nlen);
                len += nlen;
                buff[len++] = '=';
                memcpy(buff+len,vv,vlen);
                len += vlen;
            }
        }
    }
    if(buff != NULL)
        buff[len] = '\0';
    for(ii=0 ; ii<ne ; ii++)
        meCookieDelete(jar,expd[ii]);
    return buff;
}

/* Trims leading and trailing white space from ss in place */
static meUByte *
meCookieTrim(meUByte *ss)
{
    meUByte *ee;
    while((*ss == ' ') || (*ss == '\t'))
        ss++;
    ee = ss + strlen((char *) ss);
    while((ee > ss) && ((ee[-1] == ' ') || (ee[-1] == '\t')))
        ee--;
    *ee = '\0';
    return ss;
}

/* Stores Set-Cookie value ln, of a response to host and file, in the jar or removes the cookie it expires. Changes ln */
static void
meCookieStore(meIo *io, meUByte *host, meUByte *file, int secure, meUByte *ln)
{
    meRegNode *jar, *np, *cn;
    meUByte hst[meSOCK_HOST_SIZE], dom[meSOCK_HOST_SIZE], seg[meBUF_SIZE_MAX], lbuf[256];
    meUByte *nm, *vv, *ss, *ee, *an, *av, *ps=NULL, *pe, *nv, *why=NULL, cc;
    meInt now, today, expDay=0, expSec=0, day=0;
    meUInt ma=0;
    int hl, ii, hostOnly, isSecure=0, hasMax=0, hasExp=0, del=0, flags;
    
    if((ee = (meUByte *) strchr((char *) ln,';')) != NULL)
        *ee++ = '\0';
    if((vv = (meUByte *) strchr((char *) ln,'=')) == NULL)
        return;
    *vv++ = '\0';
    nm = meCookieTrim(ln);
    vv = meCookieTrim(vv);
    for(ss=nm ; (cc=*ss) != '\0' ; ss++)
        if((cc <= ' ') || (cc == 0x7f) || (cc == '/'))
            break;
    if((nm[0] == '\0') || (cc != '\0') || ((ss-nm) >= meBUF_SIZE_MAX))
        why = (meUByte *) "name";
    pe = NULL;
    dom[0] = '\0';
    while((ss = ee) != NULL)
    {
        if((ee = (meUByte *) strchr((char *) ss,';')) != NULL)
            *ee++ = '\0';
        if((av = (meUByte *) strchr((char *) ss,'=')) != NULL)
            *av++ = '\0';
        else
            av = ss + strlen((char *) ss);
        an = meCookieTrim(ss);
        av = meCookieTrim(av);
        if(!meStricmp(an,(meUByte *) "max-age"))
        {
            /* a Max-Age of 0 or less removes the cookie, a huge one saturates */
            ss = av + (av[0] == '-');
            if(!meCookieIsDigit(*ss))
                continue;
            for(ma=0 ; meCookieIsDigit(*ss) ; ss++)
                ma = (ma > ((0xffffffff - 9) / 10)) ? 0xffffffff:((ma * 10) + (*ss - '0'));
            if(*ss != '\0')
                continue;
            hasMax = 1;
            if(av[0] == '-')
                ma = 0;
        }
        else if(!meStricmp(an,(meUByte *) "expires"))
            hasExp = meCookieDate(av,&expDay,&expSec);
        else if(!meStricmp(an,(meUByte *) "domain"))
        {
            if(av[0] == '.')
                av++;
            if(meCookieHost(av,dom) < (int) strlen((char *) av))
                why = (meUByte *) "domain";
        }
        else if(!meStricmp(an,(meUByte *) "path"))
        {
            if(av[0] == '/')
            {
                ps = av;
                pe = av + strlen((char *) av);
            }
        }
        else if(!meStricmp(an,(meUByte *) "secure"))
            isSecure = 1;
    }
    if(pe == NULL)
    {
        /* the default path is the request's up to its last '/' */
        ps = pe = file;
        while(((cc=*pe) != '\0') && (cc != '?') && (cc != '#'))
            pe++;
        while((pe > ps) && (pe[-1] != '/'))
            pe--;
        if(pe > ps)
            pe--;
    }
    hl = meCookieHost(host,hst);
    if((hostOnly = meCookieDomain(hst,hl,dom)) < 0)
        why = (meUByte *) "domain";
    if(isSecure && !secure)
        why = (meUByte *) "secure over http";
    today = meCookieToday(&now);
    if(hasMax)
    {
        if(ma == 0)
            del = 1;
        else
            day = today + ((now + (meInt) (ma % 86400)) / 86400) + (meInt) (ma / 86400);
    }
    else if(hasExp)
    {
        if((expDay < today) || ((expDay == today) && (expSec <= now)))
            del = 1;
        else
            day = expDay;
    }
    if(day > 0xffff)
        day = 0xffff;
    np = NULL;
    if((why == NULL) && (((jar = regFind(NULL,meCookieRoot)) != NULL) || (!del && ((jar = regSet(NULL,meCookieRoot,NULL)) != NULL))))
    {
        if(((np = regFind(jar,dom)) == NULL) && !del)
            np = regSet(jar,dom,NULL);
        ss = ps;
        while(np != NULL)
        {
            while((ss < pe) && (*ss == '/'))
                ss++;
            if(ss >= pe)
                break;
            ii = 0;
            while((ss < pe) && (*ss != '/'))
            {
                if(ii < meBUF_SIZE_MAX-1)
                    seg[ii++] = *ss;
                ss++;
            }
            seg[ii] = '\0';
            if((cn = regFind(np,seg)) == NULL)
                cn = (del) ? NULL:regSet(np,seg,NULL);
            np = cn;
        }
        if(np != NULL)
        {
            cn = regFind(np,nm);
            if(!secure && (cn != NULL) && (regGetValue(cn) != NULL) && (meCookieValue(regGetValue(cn),&expDay,&flags) != NULL) &&
               (flags & meCOOKIE_SECURE))
                why = (meUByte *) "secure over http";
            else if(del)
            {
                if((cn != NULL) && (regGetValue(cn) != NULL))
                    meCookieDelete(jar,cn);
            }
            else if((nv = meMalloc(strlen((char *) vv) + 8)) != NULL)
            {
                sprintf((char *) nv,"%04X%s%s:%s",(unsigned int) day,(isSecure) ? "s":"",(hostOnly) ? "h":"",vv);
                regSet(np,nm,nv);
                meFree(nv);
            }
        }
    }
    if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
    {
        snprintf((char *) lbuf,sizeof(lbuf),"Cookie %.64s for %.64s: %s%s",nm,dom,(why != NULL) ? "rejected, ":((del) ? "removed":"stored"),
                 (why != NULL) ? (char *) why:"");
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,lbuf);
    }
}

/* Adds response header line ln to io->hdrBuf, a status line starts a new header (an interim response is replaced by the next)
 * and a folded line continues the last value */
static void
meSockHttpHeaderKeep(meIo *io, meUByte *ln)
{
    meUByte *ss, *vs, *ve, *dd, cc;
    meInt nl, vl, need;

    cc = ln[0];
    if(cc == '\0')
    {
        if((io->hdrStatus < 100) || (io->hdrStatus >= 200) || (io->hdrStatus == 101))
            io->hdrDone = 1;
        return;
    }
    if(((cc|0x20) == 'h') && ((ln[1]|0x20) == 't') && ((ln[2]|0x20) == 't') && ((ln[3]|0x20) == 'p') && (ln[4] == '/'))
    {
        ss = ln+5;
        while(((cc=*ss) != '\0') && (cc != ' ') && (cc != '\t'))
            ss++;
        io->hdrStatus = atoi((char *) ss);
        io->hdrLen = 0;
        io->hdrDone = 0;
        return;
    }
    if((cc == ' ') || (cc == '\t'))
    {
        if(io->hdrLen == 0)
            return;
        nl = -1;
        vs = ln;
    }
    else
    {
        for(ss=ln ; ((cc=*ss) != ':') ; ss++)
        {
            if((cc <= ' ') || (cc >= 0x7f) || (strchr("\"(),/;<=>?@[\\]{}",cc) != NULL))
                return;
        }
        if((nl = (meInt) (ss-ln)) == 0)
            return;
        vs = ss+1;
    }
    while(((cc=*vs) == ' ') || (cc == '\t'))
        vs++;
    ve = vs + strlen((char *) vs);
    while((ve > vs) && (((cc=ve[-1]) == ' ') || (cc == '\t')))
        ve--;
    vl = (meInt) (ve-vs);
    if(nl < 0)
    {
        if(vl == 0)
            return;
        /* the last value's terminator becomes the separating space */
        need = io->hdrLen + vl + 1;
    }
    else
        need = io->hdrLen + nl + vl + 2;
    if(need > io->hdrSize)
    {
        if(need < 256)
            need = 256;
        if(need < (io->hdrSize << 1))
            need = io->hdrSize << 1;
        if((dd = meRealloc(io->hdrBuf,need)) == NULL)
            return;
        io->hdrBuf = dd;
        io->hdrSize = need;
    }
    dd = io->hdrBuf + io->hdrLen;
    if(nl < 0)
        dd[-1] = ' ';
    else
    {
        for(ss=ln ; nl > 0 ; nl--)
        {
            cc = *ss++;
            *dd++ = ((cc >= 'A') && (cc <= 'Z')) ? (meUByte) (cc+0x20):cc;
        }
        *dd++ = '\0';
    }
    memcpy(dd,vs,vl);
    dd[vl] = '\0';
    io->hdrLen = (meInt) (dd + vl + 1 - io->hdrBuf);
}

/* Parses a response header line, returns 1 at the blank line ending the header, 0 for more or a negative error code */
static int
meSockHttpHeaderLine(meIo *io, meSockHttpReq *req, meUByte *ln)
{
    meUByte *ss, cc;
    meInt ll;
    
    if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,ln);
    if(io->urlOpts & meSOCKOPT_HDRVARS)
        meSockHttpHeaderKeep(io,ln);
    if(ln[0] == '\0')
    {
        if((req->status >= 100) && (req->status < 200) && (req->status != 101))
        {
            /* an interim response such as 100 Continue, the final response follows */
            req->status = 1;
            io->conn->urlLen = -1;
            io->conn->chkState = 0;
            io->conn->urlFlags &= ~meSOCKFLG_CHUNKED;
            return 0;
        }
        if(req->head || (req->status == 204) || (req->status == 304))
        {
            /* no body whatever the header says */
            io->conn->urlLen = 0;
            io->conn->chkState = 0;
            io->conn->urlFlags &= ~meSOCKFLG_CHUNKED;
        }
        if((io->conn->urlFlags & meSOCKFLG_CHUNKED) && (io->conn->urlLen >= 0))
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Invalid response, length set for chunked: %d",io->conn->urlLen);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
            }
            return -27;
        }
        return 1;
    }
    cc = (ln[0]|0x20);
    if(cc == 'h')
    {
        if(((ln[1]|0x20) == 't') && ((ln[2]|0x20) == 't') && ((ln[3]|0x20) == 'p') &&
           (ln[4] == '/') && (ln[5] >= '1') && (ln[5] <= '9'))
        {
            if((ln[5] == '1') && (ln[6] == '.') && (ln[7] == '0'))
                /* HTTP/1.0 closes the connection after its reply */
                io->conn->urlFlags |= meSOCKFLG_CLOSE;
            ss = ln+5;
            while(((cc=*++ss) != '\0') && (cc != ' ') && (cc != '\t'))
                ;
            if((req->status = atoi((char *) ss)) <= 0)
                req->status = 1;
        }
    }
    else if(cc == 'c')
    {
        if(((ln[1]|0x20) == 'o') && ((ln[2]|0x20) == 'n'))
        {
            if(((ln[3]|0x20) == 't') && ((ln[4]|0x20) == 'e') && ((ln[5]|0x20) == 'n') && ((ln[6]|0x20) == 't') && (ln[7] == '-') && ((ln[8]|0x20) == 'l') &&
               ((ln[9]|0x20) == 'e') && ((ln[10]|0x20) == 'n') && ((ln[11]|0x20) == 'g') && ((ln[12]|0x20) == 't') && ((ln[13]|0x20) == 'h') && (ln[14] == ':'))
                io->conn->urlLen = atoi((char *) ln+15);
            else if(((ln[3]|0x20) == 'n') && ((ln[4]|0x20) == 'e') && ((ln[5]|0x20) == 'c') && ((ln[6]|0x20) == 't') && ((ln[7]|0x20) == 'i') &&
                    ((ln[8]|0x20) == 'o') && ((ln[9]|0x20) == 'n') && (ln[10] == ':'))
            {
                ss = ln+11;
                while(((cc=*ss++) == ' ') || (cc == '\t'))
                    ;
                if((cc|0x20) == 'c')
                    /* Connection: close */
                    io->conn->urlFlags |= meSOCKFLG_CLOSE;
            }
        }
    }
    else if(cc == 'k')
    {
        if(((ln[1]|0x20) == 'e') && ((ln[2]|0x20) == 'e') && ((ln[3]|0x20) == 'p') && (ln[4] == '-') &&
           ((ln[5]|0x20) == 'a') && ((ln[6]|0x20) == 'l') && ((ln[7]|0x20) == 'i') && ((ln[8]|0x20) == 'v') &&
           ((ln[9]|0x20) == 'e') && (ln[10] == ':'))
        {
            ss = ln+11;
            while((cc=*ss++) != '\0')
            {
                if(((cc|0x20) == 't') && ((ss[0]|0x20) == 'i') && ((ss[1]|0x20) == 'm') && ((ss[2]|0x20) == 'e') &&
                   ((ss[3]|0x20) == 'o') && ((ss[4]|0x20) == 'u') && ((ss[5]|0x20) == 't') && (ss[6] == '='))
                {
                    ll = atoi((char *) ss+7);
                    if(ll <= 0)
                        io->conn->urlFlags |= meSOCKFLG_CLOSE;
                    else
                        io->conn->timeout = (ll * 1000) - 500;
                    break;
                }
            }
        }
    }
    else if(cc == 'l')
    {
        if(((ln[1]|0x20) == 'o') && ((ln[2]|0x20) == 'c') && ((ln[3]|0x20) == 'a') && ((ln[4]|0x20) == 't') &&
           ((ln[5]|0x20) == 'i') && ((ln[6]|0x20) == 'o') && ((ln[7]|0x20) == 'n') && (ln[8] == ':'))
        {
            /* The requested file is not here, its at the given location - could/should check the http return code (stored in req->status) to check its a 3?? */
            ss = ln+9;
            while(((cc=*ss) == ' ') || (cc == '\t'))
                ss++;
            if(cc != '\0')
            {
                if(strlen((char *) ss) >= meSOCK_BUFF_SIZE)
                {
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Redirect location too long");
                    return -29;
                }
                strcpy((char *) req->rbuff,(char *) ss);
                /* This is only a redirection if the HTTP response status code returned is 3##, e.g. if its 201 created, 
                 * then this URL is the location of the new resource and not to be redirected to. */
                if((req->status == 1) || ((req->status >= 300) && (req->status < 400)))
                    req->status = 0;
            }
        }
    }
    else if(cc == 't')
    {
        if(((ln[1]|0x20) == 'r') && ((ln[2]|0x20) == 'a') && ((ln[3]|0x20) == 'n') && ((ln[4]|0x20) == 's') &&
           ((ln[5]|0x20) == 'f') && ((ln[6]|0x20) == 'e') && ((ln[7]|0x20) == 'r') && (ln[8] == '-') && ((ln[9]|0x20) == 'e') &&
           ((ln[10]|0x20) == 'n') && ((ln[11]|0x20) == 'c') && ((ln[12]|0x20) == 'o') && ((ln[13]|0x20) == 'd') && ((ln[14]|0x20) == 'i') &&
           ((ln[15]|0x20) == 'n') && ((ln[16]|0x20) == 'g') && (ln[17] == ':'))
        {
            ss = ln+18;
            while(((cc=*ss++) == ' ') || (cc == '\t'))
                ;
            if((cc == 'c') && ((ss[0]|0x20) == 'h') && ((ss[1]|0x20) == 'u') && ((ss[2]|0x20) == 'n') && ((ss[3]|0x20) == 'k') && ((ss[4]|0x20) == 'e') && ((ss[5]|0x20) == 'd'))
            {
                io->conn->urlFlags |= meSOCKFLG_CHUNKED;
                io->conn->chkState = meCHK_SIZE;
                io->conn->chkLen = -1;
                ss += 6;
                while(((cc=*ss++) == ' ') || (cc == '\t'))
                    ;
            }
            if(cc != '\0')
            {
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                {
                    snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Unsupported transfer encoding: %s",ss-1);
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
                }
                return -26;
            }
        }
    }
    else if(cc == 's')
    {
        if((io->urlOpts & meSOCKOPT_COOKIE_UPDT) && ((ln[1]|0x20) == 'e') && ((ln[2]|0x20) == 't') && (ln[3] == '-') &&
           ((ln[4]|0x20) == 'c') && ((ln[5]|0x20) == 'o') && ((ln[6]|0x20) == 'o') && ((ln[7]|0x20) == 'k') && ((ln[8]|0x20) == 'i') &&
           ((ln[9]|0x20) == 'e') && (ln[10] == ':'))
            meCookieStore(io,req->host,req->file,(req->flags & meSOCKFLG_USE_SSL),ln+11);
    }
    return 0;
}

/* A new connection is up, records what it is for reuse and builds the request */
static int
meSockHttpConnected(meIo *io, meSockHttpReq *req)
{
    io->conn->urlPrt = req->port;
    strncpy((char *) io->conn->urlHst,(char *) req->host,meSOCK_HOST_SIZE-1);
    io->conn->urlHst[meSOCK_HOST_SIZE-1] = '\0';
    io->conn->urlUsr[0] = '\0';
    meSockLogConnect(io,"New","");
    return meSockHttpRequest(io,req);
}

static int meSockHttpRetry(meIo *io, meSockHttpReq *req);

/* Runs the request until it would block, returns a meSOCKRET_WANT_* to wait for, 0 when the header is read or a negative
 * error code */
static int
meSockHttpStep(meIo *io, meSockHttpReq *req)
{
    meConnect *cn=io->conn;
    meUByte *ss;
    meInt ret;
    int err;
    
    if(req->state == meSOCKST_CONNECT)
    {
#ifdef _WIN32
        int ll=sizeof(err);
#else
        socklen_t ll=sizeof(err);
#endif
        if(getsockopt(cn->sck,SOL_SOCKET,SO_ERROR,(char *) &err,&ll) < 0)
            err = meSocketGetError();
        if(err != 0)
            return meSockHttpFail(io,req,-1,err);
        if(req->flags & meSOCKFLG_USE_SSL)
            req->state = meSOCKST_TLS;
        else
        {
            if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"Connected on socket %x",(unsigned int) cn->sck);
                ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,req->rbuff);
            }
            if((ret = meSockHttpConnected(io,req)) < 0)
                return ret;
        }
    }
#if MEOPT_OPENSSL
    if(req->state == meSOCKST_TLS)
    {
        SSL *ssl=(SSL *) cn->ssl;
        if((ret=OPENSSLFunc(SSL_connect)(ssl)) < 1)
        {
            if((err = OPENSSLFunc(SSL_get_error)(ssl,ret)) == SSL_ERROR_WANT_READ)
                return meSOCKRET_WANT_READ;
            if(err == SSL_ERROR_WANT_WRITE)
                return meSOCKRET_WANT_WRITE;
            return meSockHttpFail(io,req,ret,err);
        }
        if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
        {
            snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"SSL connected on socket %x, version: %s, cipher: %s",(unsigned int) cn->sck,OPENSSLFunc(SSL_get_version)(ssl),
                     OPENSSLFunc(SSL_CIPHER_get_name)(OPENSSLFunc(SSL_get_current_cipher)(ssl)));
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,req->rbuff);
        }
        if(!meSockCheckCertificate(io,(char *) req->sni,req->rbuff))
        {
            meSockClose(io,1);
            return -18;
        }
        cn->urlFlags |= meSOCKFLG_SHUTDOWN;
        if((ret = meSockHttpConnected(io,req)) < 0)
            return ret;
    }
#endif
    if(req->state == meSOCKST_SEND)
    {
        for(;;)
        {
            while(req->sndPos < req->sndLen)
            {
                /* after a want the retry must pass the same buffer and length, as sndPos is unchanged */
                if((ret = meSockSend(io,req->sndBuf+req->sndPos,req->sndLen-req->sndPos,&err)) < -1)
                    return ret;
                if(ret < 0)
                {
#ifndef _WIN32
#if MEOPT_OPENSSL
                    if(req->flags & meSOCKFLG_USE_SSL)
                    {
                        if((err == SSL_ERROR_SYSCALL) && (meSocketGetError() == EPIPE))
                            err = EPIPE;
                        else if(err == EPIPE)
                            /* this should never be the case as EPIPE == 32 and highest ssl err is 11, but better safe */
                            err = -1;
                    }
#endif
                    if((err == EPIPE) && req->kept)
                    {
                        if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
                            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "meSock Info: Closing connection as server shutdown");
                        return meSockHttpRetry(io,req);
                    }
#endif
                    return meSockHttpFail(io,req,ret,err);
                }
                req->sndPos += ret;
            }
            req->body = 1;
            if(req->pcCur >= req->pcCount)
                break;
            if((ss = meSockHttpFill(io,req,req->sndBase)) == NULL)
            {
                meSockClose(io,1);
                return -22;
            }
            req->sndBuf = req->sndBase;
            req->sndLen = (meInt) (ss-req->sndBuf);
            req->sndPos = 0;
        }
        if(req->pfp != NULL)
        {
            fclose(req->pfp);
            req->pfp = NULL;
        }
        if(cn->rbuf == NULL)
        {
            if((cn->rbuf = meMalloc(meSOCK_RBUF_SIZE)) == NULL)
            {
                meSockClose(io,1);
                return -28;
            }
            cn->rbufSize = meSOCK_RBUF_SIZE;
        }
        cn->rbufPos = cn->rbufLen = 0;
        req->status = 1;
        req->state = meSOCKST_HEADER;
        if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "HTTP Response header:");
    }
    if(req->state == meSOCKST_HEADER)
    {
        meUByte *ee;
        for(;;)
        {
            /* read in blocks, a partial line is carried to the next read and the body read with the header is left for meSockRead */
            while((cn->rbufPos < cn->rbufLen) && ((ee = (meUByte *) memchr(cn->rbuf+cn->rbufPos,'\n',cn->rbufLen-cn->rbufPos)) != NULL))
            {
                ss = cn->rbuf+cn->rbufPos;
                cn->rbufPos = (meInt) (ee+1-cn->rbuf);
                if((ee > ss) && (ee[-1] == '\r'))
                    ee--;
                *ee = '\0';
                req->kept = 0;
                if((ret = meSockHttpHeaderLine(io,req,ss)) < 0)
                {
                    meSockClose(io,1);
                    io->conn->urlLen = 0;
                    return ret;
                }
                if(ret > 0)
                {
                    req->state = meSOCKST_BODY;
                    return 0;
                }
            }
            if(cn->rbufPos > 0)
            {
                cn->rbufLen -= cn->rbufPos;
                memmove(cn->rbuf,cn->rbuf+cn->rbufPos,cn->rbufLen);
                cn->rbufPos = 0;
            }
            if(cn->rbufLen == cn->rbufSize)
            {
                if((cn->rbufSize >= meSOCK_RBUF_MAX) || ((ee = meRealloc(cn->rbuf,cn->rbufSize*2)) == NULL))
                {
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Response header line too long");
                    meSockClose(io,1);
                    io->conn->urlLen = 0;
                    return -28;
                }
                cn->rbuf = ee;
                cn->rbufSize *= 2;
            }
            if((ret = meSockRecvRaw(io,cn->rbuf+cn->rbufLen,cn->rbufSize-cn->rbufLen,&err)) > 0)
                cn->rbufLen += ret;
            else if(ret < -1)
                return ret;
            /* a request with form data is not sent again as the server may have acted on it */
            else if(req->kept && !req->noRetry)
            {
                if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
                    ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "meSock Info: Reconnecting as server closed the connection");
                return meSockHttpRetry(io,req);
            }
            else
                return meSockHttpFail(io,req,ret,err);
        }
    }
    return 0;
}

/* Gets a kept connection or starts a new one, then steps the request */
static int
meSockHttpStart(meIo *io, meSockHttpReq *req)
{
    meSOCKET sck;
    meInt ret;
    int err;
    
    req->kept = 0;
    req->pfp = NULL;
    if(meSockConnectGet(io,req->flags,req->host,req->port,req->user) < 0)
        return -1;
    if(meSockIsInUse(io))
    {
        if((io->conn->urlFlags & meSOCKFLG_CLOSE) || (io->conn->urlPrt != req->port) || (io->conn->urlLen < 0) || ((sck=io->conn->sck) == meBadSocket) ||
           (io->conn->rbufPos < io->conn->rbufLen) ||
           ((io->conn->urlFlags & (meSOCKFLG_USE_SSL|meSOCKFLG_CTRL_INUSE)) != (req->flags & (meSOCKFLG_USE_SSL|meSOCKFLG_CTRL_INUSE))) ||
           strcmp((char *) io->conn->urlHst,(char *) req->host) ||
           strcmp((char *) io->conn->urlUsr,((req->user == NULL) ? "":(char *) req->user)))
            meSockClose(io,1);
        else
        {
            /* Writing to a socket the server has shut down (half-open) does not fail on Windows, nor the first write on UNIX, so
             * poll to see if there is anything to read. This works because when the server sends a FIN an attempt to read will
             * succeed with a length of 0 indicating the end, if there actually is something to read we still want to close the
             * socket as things must have gone horribly out of sync! Windows ignores select's first argument, UNIX needs sck+1. */
            fd_set rfds;
            struct timeval tv;
            tv.tv_sec = 0;
            tv.tv_usec = 0;
            FD_ZERO(&rfds);
            FD_SET(sck,&rfds);
            if((select((int) sck+1,&rfds,NULL,NULL,&tv) == 1) && FD_ISSET(sck,&rfds))
            {
                if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
                    ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "meSock Info: Closing connection as server shutdown");
                meSockClose(io,1);
            }
        }
    }
    io->conn->urlLen = -1;
    io->conn->chkLen = 0;
    io->conn->chkState = 0;
    io->conn->timeout = meSOCKET_TIMEOUT;
    if(meSockIsInUse(io))
    {
        meSockLogConnect(io,"Reusing","");
        req->kept = 1;
        io->conn->urlFlags = (io->conn->urlFlags & (meSOCKFLG_SHUTDOWN|meSOCKFLG_NONBLOCK)) | req->flags;
        if((ret = meSockHttpRequest(io,req)) < 0)
            return ret;
#if MEOPT_OPENSSL == 0
    }
    else if(req->flags & meSOCKFLG_USE_SSL)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: HTTPS not supported in this build");
        return -24;
#endif
    }
    else
    {
        struct sockaddr_in sa;
        struct hostent *hp=NULL;
#if MEOPT_OPENSSL
        SSL *ssl=NULL;
#endif
        
        req->state = meSOCKST_CONNECT;
        io->conn->urlHome = NULL;
        io->conn->sck = meBadSocket;
        io->conn->ctrlSck = meBadSocket;
#if MEOPT_OPENSSL
        io->conn->ssl = NULL;
        io->conn->ctrlSsl = NULL;
        if(req->flags & meSOCKFLG_USE_SSL)
            OPENSSLFunc(ERR_clear_error)();
#endif
        io->conn->urlPrt = -1;
        if(io->urlOpts & meSOCKOPT_LOG_STATUS)
        {
            snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"Connecting to %s:%d",req->host,(req->port) ? req->port:((req->flags & meSOCKFLG_USE_SSL) ? 443:80));
            ffSUrlLogger(io,meSOCKOPT_LOG_STATUS,req->rbuff);
        }
        if((strlen((char *) req->host) >= meSOCK_HOST_SIZE) ||
           ((hp = gethostbyname((char *) req->host)) == NULL) ||
           (hp->h_length > ((int) sizeof(struct in_addr))) ||
           (hp->h_addrtype != AF_INET))
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to get host [%s] %d",req->host,(hp == NULL) ? meSocketGetError():-1);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
            }
            return -11;
        }
        memset(&sa,0,sizeof(sa));
        sa.sin_family = AF_INET;
        memcpy(&sa.sin_addr.s_addr,hp->h_addr,hp->h_length);
        if(req->port)
            sa.sin_port=htons(req->port);
        else if(req->flags & meSOCKFLG_USE_SSL)
            sa.sin_port=htons(443);
        else
            sa.sin_port=htons(80);

#if MEOPT_OPENSSL
        if(req->flags & meSOCKFLG_USE_SSL)
        {
            if((ssl=OPENSSLFunc(SSL_new)(meSockCtx)) == NULL)
            {
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSockHttp Error: Failed to create new SSL");
                return -12;
            }
            /* kept for the certificate check once the handshake completes */
            meSockHostnameGetSni((char *) req->host,(char *) req->sni);
            if(!meSockIsValidIpAddress((char *) req->sni))
            {
                // SSL_set_tlsext_host_name(ssl,sni);
                long rc = OPENSSLFunc(SSL_ctrl)(ssl,SSL_CTRL_SET_TLSEXT_HOSTNAME,TLSEXT_NAMETYPE_host_name,(void *) req->sni);
                if(rc == 0)
                {
                    OPENSSLFunc(SSL_free)(ssl);
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to set TLS server-name indication");
                    return -13;
                }
            }
        }
#endif

        if((sck=meSocketOpen(AF_INET,SOCK_STREAM,IPPROTO_TCP)) == meBadSocket)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create socket");
#if MEOPT_OPENSSL
            if(ssl != NULL)
                OPENSSLFunc(SSL_free)(ssl);
#endif
            return -14;
        }
        io->conn->sck = sck;
#if MEOPT_OPENSSL
        io->conn->ssl = ssl;
#endif
        io->conn->urlFlags = req->flags;
        {
            /* without this a request sent in more than one write waits for the server's delayed ack, 200ms on Windows */
            int on=1;
            if((ret=setsockopt(sck,IPPROTO_TCP,TCP_NODELAY,(char *) &on,sizeof(on))) < 0)
            {
                if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Warning: Failed to set no delay %d,%d",ret,meSocketGetError());
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,req->rbuff);
                }
            }
        }
        /* SO_SNDTIMEO and SO_RCVTIMEO have no effect, the timeouts are applied by meSockWait */
        if(meSockSetNonBlock(sck) < 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set socket non-blocking - error %d",meSocketGetError());
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
            }
            meSockClose(io,1);
            return -14;
        }
        io->conn->urlFlags |= meSOCKFLG_NONBLOCK;

#if MEOPT_OPENSSL
        /*Bind the socket to the SSL structure*/
        if((ssl != NULL) && ((ret = OPENSSLFunc(SSL_set_fd)(ssl,(int) sck)) < 1))
        {
            err = OPENSSLFunc(SSL_get_error)(ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set SSL fd - error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
            }
            meSockGetSSLErrors(io,req->rbuff);
            meSockClose(io,1);
            return -15;
        }
#endif
        /* Connect to the server, TCP/IP layer, the step checks the result once the socket is writable */
        if(meSocketConnect(sck,(struct sockaddr*) &sa,sizeof(sa)) != 0)
        {
            if(!meSocketInProgress(err = meSocketGetError()))
                return meSockHttpFail(io,req,-1,err);
            return meSOCKRET_WANT_WRITE;
        }
    }
    return meSockHttpStep(io,req);
}

/* The server closed a kept connection before responding, the request is sent again on another */
static int
meSockHttpRetry(meIo *io, meSockHttpReq *req)
{
    if(req->pfp != NULL)
    {
        fclose(req->pfp);
        req->pfp = NULL;
    }
    meSockClose(io,1);
    return meSockHttpStart(io,req);
}

static void
meSockHttpFree(meSockHttpReq *req)
{
    meInt ii;
    if(req->pfp != NULL)
        fclose(req->pfp);
    meNullFree(req->host);
    meNullFree(req->user);
    meNullFree(req->pass);
    meNullFree(req->file);
    meNullFree(req->hdr);
    meNullFree(req->cookie);
    if(req->pcs != NULL)
    {
        for(ii=0 ; ii<req->pcCount ; ii++)
        {
            meNullFree(req->pcs[ii].data);
            meNullFree(req->pcs[ii].fname);
        }
        meFree(req->pcs);
    }
    meNullFree(req->sndBase);
    meFree(req);
}

static meUByte *
meSockStrdup(meUByte *ss, int *err)
{
    meUByte *dd;
    if(ss == NULL)
        return NULL;
    if((dd = meStrdup(ss)) == NULL)
        *err = 1;
    return dd;
}

/* Adds a memory piece of len bytes (copied) or a file piece, a file name starting with a '*' is the buffer named by the rest,
 * which is copied as write-buffer would save it. len < 0 strips the file's or buffer's final line end. Returns 0, -1 on a
 * malloc failure or -19 if the file or buffer cannot be read */
static int
meSockPieceAdd(meSockHttpReq *req, meUByte *data, meInt len, meUByte *fname)
{
    meSockPiece *pc;
    if((req->pcCount & 7) == 0)
    {
        if((pc = meRealloc(req->pcs,(req->pcCount+8)*sizeof(meSockPiece))) == NULL)
            return -1;
        req->pcs = pc;
    }
    pc = req->pcs + req->pcCount;
    memset(pc,0,sizeof(meSockPiece));
    if(fname == NULL)
    {
        if((pc->data = meMalloc(len+1)) == NULL)
            return -1;
        memcpy(pc->data,data,len);
        pc->len = len;
    }
    else
    {
        FILE *fp;
        meUByte bb[2];
        long ll;
        if((pc->fname = meStrdup(fname)) == NULL)
            return -1;
        req->pcCount++;
        if(*fname == '*')
        {
            meBuffer *bp;
            if(((bp = bfind(fname+1,0)) == NULL) || ((pc->data = ffWriteBufferMemory(bp,&pc->len,(len < 0))) == NULL))
                return -19;
            req->bodyLen += pc->len;
            return 0;
        }
        if((fp = fopen((char *) fname,"rb")) == NULL)
            return -19;
        fseek(fp,0,SEEK_END);
        if((ll = ftell(fp)) < 0)
            ll = -1;
        else if((len < 0) && (ll > 0))
        {
            /* a text value from a file, the end of its last line is not part of it */
            meInt ss=(ll > 1) ? 2:1;
            fseek(fp,-ss,SEEK_END);
            if(fread(bb,1,ss,fp) != (size_t) ss)
                ll = -1;
            else if((ss == 2) && (bb[0] == '\r') && (bb[1] == '\n'))
                len = 2;
            else if((bb[ss-1] == '\n') || (bb[ss-1] == '\r'))
                len = 1;
            else
                len = 0;
        }
        fclose(fp);
        if((ll < 0) || (ll > 0x7fffffff))
            return -19;
        pc->size = (meInt) ll;
        pc->len = pc->size - ((len > 0) ? len:0);
        req->bodyLen += pc->len;
        return 0;
    }
    req->bodyLen += pc->len;
    req->pcCount++;
    return 0;
}

/* Copies len bytes of ss to dd as a Content-Disposition quoted value, a " CR or LF is encoded as in an HTML form. Returns the end */
static meUByte *
meSockDispQuote(meUByte *dd, meUByte *ss, meInt len)
{
    meUByte cc;
    *dd++ = '"';
    while(--len >= 0)
    {
        if((cc = *ss++) == '"')
            dd += sprintf((char *) dd,"%%22");
        else if(cc == '\r')
            dd += sprintf((char *) dd,"%%0D");
        else if(cc == '\n')
            dd += sprintf((char *) dd,"%%0A");
        else
            *dd++ = cc;
    }
    *dd++ = '"';
    return dd;
}

/* Splits %http-post-form into its parts, see the http-post-form documentation. Returns 0, -21 for an invalid form, which is
 * logged, -19 for a file that cannot be read or -1 on a malloc failure */
static int
meSockHttpForm(meIo *io, meSockHttpReq *req, meUByte *form)
{
    meUByte *pp, *ie, *nm, *ne, *vv, *ve, *fn, *fe, *ty, *te, *op, *oe, *hh, *dd, sep, tt;
    meInt ll;
    int ret;
    
    if(((sep = *form) == '\0') || (form[1] == '\0'))
        goto form_error;
    for(pp=form+1 ; *pp != '\0' ; pp = (*ie == '\0') ? ie:ie+1)
    {
        if((ie = (meUByte *) strchr((char *) pp,sep)) == NULL)
            ie = pp + strlen((char *) pp);
        if(ie == pp)
            continue;
        tt = *pp;
        nm = pp+1;
        for(ne=nm ; (ne < ie) && (*ne != '=') ; ne++)
            ;
        if((ne == nm) || (ne == ie) || ((tt != 't') && (tt != 'f') && (tt != 'p')))
            goto form_error;
        vv = ne+1;
        ve = ie;
        fn = ty = NULL;
        fe = te = NULL;
        if(tt != 't')
        {
            for(ve=vv ; (ve < ie) && (*ve != ';') ; ve++)
                ;
            if((ve == vv) || ((*vv == '*') && (ve == vv+1)))
                goto form_error;
            for(op=ve ; op < ie ; op=oe)
            {
                for(oe=op+1 ; (oe < ie) && (*oe != ';') ; oe++)
                    ;
                if((tt == 'f') && ((oe-op) > 10) && !strncmp((char *) op,";filename=",10))
                {
                    fn = op+10;
                    fe = oe;
                }
                else if(((oe-op) > 6) && !strncmp((char *) op,";type=",6))
                {
                    ty = op+6;
                    te = oe;
                }
                else
                    goto form_error;
            }
            if((tt == 'f') && (fn == NULL))
            {
                if(*vv == '*')
                {
                    /* a buffer's file name, or the buffer name */
                    meBuffer *bp;
                    meUByte cc=*ve;
                    *ve = '\0';
                    bp = bfind(vv+1,0);
                    *ve = cc;
                    if((bp != NULL) && (bp->fileName != NULL))
                    {
                        fn = getFileBaseName(bp->fileName);
                        fe = fn + strlen((char *) fn);
                    }
                    else
                    {
                        fn = vv+1;
                        fe = ve;
                    }
                }
                else
                {
                    for(fn=fe=ve ; (fn > vv) && (fn[-1] != '/') && (fn[-1] != '\\') ; fn--)
                        ;
                }
            }
        }
        /* the part header, a CR LF ends the previous part's content */
        ll = (meInt) (256 + 3*(ne-nm) + ((fn == NULL) ? 0:3*(fe-fn)) + ((ty == NULL) ? 0:(te-ty)));
        if((hh = meMalloc(ll)) == NULL)
            return -1;
        dd = hh;
        if(req->pcCount)
        {
            *dd++ = '\r';
            *dd++ = '\n';
        }
        dd += sprintf((char *) dd,"--%s\r\nContent-Disposition: form-data; name=",req->ctype+30);
        dd = meSockDispQuote(dd,nm,(meInt) (ne-nm));
        if(fn != NULL)
        {
            strcpy((char *) dd,"; filename=");
            dd = meSockDispQuote(dd+11,fn,(meInt) (fe-fn));
        }
        if(ty != NULL)
            dd += sprintf((char *) dd,"\r\nContent-Type: %.*s",(int) (te-ty),ty);
        else if(tt == 'f')
            dd += sprintf((char *) dd,"\r\nContent-Type: application/octet-stream");
        memcpy(dd,"\r\n\r\n",4);
        dd += 4;
        ret = meSockPieceAdd(req,hh,(meInt) (dd-hh),NULL);
        meFree(hh);
        if(ret < 0)
            return ret;
        if(tt == 't')
            ret = meSockPieceAdd(req,vv,(meInt) (ve-vv),NULL);
        else if((ve-vv) >= meSOCK_BUFF_SIZE)
            goto form_error;
        else
        {
            memcpy(req->rbuff,vv,ve-vv);
            req->rbuff[ve-vv] = '\0';
            ret = meSockPieceAdd(req,NULL,(tt == 'p') ? -1:0,req->rbuff);
        }
        if(ret < 0)
        {
            if((ret == -19) && (io->urlOpts & meSOCKOPT_LOG_ERROR))
            {
                snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read post form file or buffer [%s]",req->pcs[req->pcCount-1].fname);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
            }
            return ret;
        }
    }
    if(req->pcCount == 0)
        goto form_error;
    dd = req->rbuff;
    dd += sprintf((char *) dd,"\r\n--%s--\r\n",req->ctype+30);
    return meSockPieceAdd(req,req->rbuff,(meInt) (dd-req->rbuff),NULL);
form_error:
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Invalid %%http-post-form [%s]",form);
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
    }
    return -21;
}

/* Tests for a Content-Type header in hdr, case insensitively */
static int
meSockHdrHasCType(meUByte *hdr)
{
    meUByte *ss;
    if(hdr == NULL)
        return 0;
    if(*hdr == ':')
    {
        /* skip the :VERB: */
        if((ss = (meUByte *) strchr((char *) hdr+1,':')) == NULL)
            return 0;
        hdr = ss+1;
    }
    for(ss=hdr ; *ss != '\0' ; ss++)
        if(((ss == hdr) || (ss[-1] == '\n')) && !meStrnicmp(ss,(meUByte *) "Content-Type:",13))
            return 1;
    return 0;
}

/* Creates a request with copies of its strings and the body as pieces, the send buffer has room for the header and a block of
 * the body. At most one of fdLen form data, postFName and postForm may be given. Returns NULL with *rr the error */
static meSockHttpReq *
meSockHttpNew(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *user, meUByte *pass, meUByte *file, meUByte *hdr,
              meInt fdLen, meUByte *frmData, meUByte *postFName, meUByte *postForm, int *rr)
{
    meSockHttpReq *req;
    meInt ll;
    int err=0, hasCType;
    
    if((req = meMalloc(sizeof(meSockHttpReq))) == NULL)
    {
        *rr = -1;
        return NULL;
    }
    memset(req,0,sizeof(meSockHttpReq));
    req->host = meSockStrdup(host,&err);
    req->user = meSockStrdup(user,&err);
    req->pass = meSockStrdup(pass,&err);
    req->file = meSockStrdup(file,&err);
    req->hdr = meSockStrdup(hdr,&err);
    if(io->urlOpts & meSOCKOPT_COOKIE_SEND)
        req->cookie = meCookieGet(host,file,(flags & meSOCKFLG_USE_SSL));
    ll = meFIOBUFSIZ + 1024 + (meInt) strlen((char *) file) + (meInt) strlen((char *) host);
    if(hdr != NULL)
        ll += (meInt) strlen((char *) hdr);
    if(req->cookie != NULL)
        ll += (meInt) strlen((char *) req->cookie);
    if(user != NULL)
        ll += 2 * (meInt) strlen((char *) user);
    if(pass != NULL)
        ll += 2 * (meInt) strlen((char *) pass);
    req->sndSize = ll;
    if(err || ((req->sndBase = meMalloc(ll)) == NULL))
    {
        *rr = -1;
        meSockHttpFree(req);
        return NULL;
    }
    req->port = port;
    req->flags = flags;
    
    hasCType = meSockHdrHasCType(hdr);
    err = 0;
    if(((fdLen > 0) + (postFName != NULL) + (postForm != NULL)) > 1)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Only one of %http-post-data, %http-post-file and %http-post-form may be set");
        err = -21;
    }
    else if(fdLen > 0)
    {
        req->hasBody = req->noRetry = 1;
        if(!hasCType)
            strcpy((char *) req->ctype,"application/x-www-form-urlencoded");
        err = meSockPieceAdd(req,frmData,fdLen,NULL);
    }
    else if(postFName != NULL)
    {
        req->hasBody = 1;
        if(!hasCType)
            strcpy((char *) req->ctype,"application/octet-stream");
        err = meSockPieceAdd(req,NULL,0,postFName);
        if((err == -19) && (io->urlOpts & meSOCKOPT_LOG_ERROR))
        {
            snprintf((char *) req->rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read post file or buffer [%s]",postFName);
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,req->rbuff);
        }
    }
    else if(postForm != NULL)
    {
        req->hasBody = 1;
        if(hasCType)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: %http-post-form cannot be used with a Content-Type in %http-header");
            err = -21;
        }
        else
        {
            if(meRndSeed[0] == 0)
                meXoshiro128Seed();
            sprintf((char *) req->ctype,"multipart/form-data; boundary=----meBoundary%08x%08x%08x%08x",meXoshiro128Next(),
                    meXoshiro128Next(),meXoshiro128Next(),meXoshiro128Next());
            err = meSockHttpForm(io,req,postForm);
        }
    }
    if(err < 0)
    {
        *rr = err;
        meSockHttpFree(req);
        return NULL;
    }
    return req;
}

/* The documented meSOCKRES_* $result for a meSockHttpOpen error */
int
meSockHttpResult(int err)
{
    switch(err)
    {
    case -11:
        return meSOCKRES_HOST;
    case -16:
        return meSOCKRES_CONNECT;
    case -17:
    case -24:
        return meSOCKRES_TLS;
    case -18:
        return meSOCKRES_CERT;
    case -19:
    case -22:
        return meSOCKRES_POSTFILE;
    case -20:
        return meSOCKRES_SEND;
    case -25:
    case -26:
    case -27:
    case -28:
        return meSOCKRES_HEADER;
    case -29:
        return meSOCKRES_REDIRECT;
    }
    return meSOCKRES_REQUEST;
}

#define meSockIsWant(ret) (((ret) == meSOCKRET_WANT_READ) || ((ret) == meSOCKRET_WANT_WRITE))

/* Creates and starts a request. Returns a meSOCKRET_WANT_* to wait for with the request's deadline set, 0 when the response
 * header is read or a negative error code, the request is in *reqp unless it could not be created */
int
meSockHttpBegin(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *user, meUByte *pass, meUByte *file, meUByte *hdr,
                meInt fdLen, meUByte *frmData, meUByte *postFName, meUByte *postForm, meSockHttpReq **reqp)
{
    meSockHttpReq *req;
    int ret;
    
    *reqp = NULL;
    /* once the sockets are set up a failure is loading OpenSSL */
    if(meSockSetup(io,flags) < 0)
        return ((flags & meSOCKFLG_USE_SSL) && meSockHasInit) ? -24:-1;
    if((req = meSockHttpNew(io,flags | (io->urlOpts & meSOCKOPT_CLOSE) | meSOCKFLG_INUSE,host,port,user,pass,file,hdr,
                            fdLen,frmData,postFName,postForm,&ret)) == NULL)
    {
        if((ret == -1) && (io->urlOpts & meSOCKOPT_LOG_ERROR))
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to allocate the request");
        return ret;
    }
    *reqp = req;
    ret = meSockHttpStart(io,req);
    if(meSockIsWant(ret))
        req->deadline = meSockDeadline(ret);
    return ret;
}

/* Steps a request after the wait for want, which timed out unless ready. Returns as meSockHttpBegin */
int
meSockHttpContinue(meIo *io, meSockHttpReq *req, int want, int ready)
{
    int ret;
    if(ready)
        ret = meSockHttpStep(io,req);
    else
    {
        meSockTimeoutLog(io,want);
        ret = meSockHttpFail(io,req,want,0);
    }
    if(meSockIsWant(ret))
        req->deadline = meSockDeadline(ret);
    return ret;
}

meTime
meSockHttpDeadline(meSockHttpReq *req)
{
    return req->deadline;
}

/* The request's meSOCKST_* state */
int
meSockHttpState(meSockHttpReq *req)
{
    return req->state;
}

/* The response's status once the header is read, 0 for a redirect with the location copied to rbuff */
int
meSockHttpStatus(meSockHttpReq *req, meUByte *rbuff)
{
    if(req->status == 0)
        strcpy((char *) rbuff,(char *) req->rbuff);
    return req->status;
}

void
meSockHttpEnd(meSockHttpReq *req)
{
    if(req != NULL)
        meSockHttpFree(req);
}

/* The sync request, waits on the socket until the response header is read. Returns the status as meSockHttpStatus or a
 * negative error code */
int
meSockHttpOpen(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *user, meUByte *pass, meUByte *file, meUByte *hdr,
               meInt fdLen, meUByte *frmData, meUByte *postFName, meUByte *postForm, meUByte *rbuff)
{
    meSockHttpReq *req;
    int ret, err;
    
    ret = meSockHttpBegin(io,flags,host,port,user,pass,file,hdr,fdLen,frmData,postFName,postForm,&req);
    while(meSockIsWant(ret))
        ret = (meSockWaitFor(io,io->conn->sck,ret,req->deadline,&err) > 0) ? meSockHttpContinue(io,req,ret,1):meSockHttpFail(io,req,ret,err);
    if(ret >= 0)
        ret = meSockHttpStatus(req,rbuff);
    meSockHttpEnd(req);
    return ret;
}

static meInt
meSockControlReadLine(meIo *io, meUByte *buff)
{
    meUByte *dd=buff, cc;
    meInt ret, err, ll=meSOCK_BUFF_SIZE;

    for(;;)
    {
#if MEOPT_OPENSSL
        if(io->conn->urlFlags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL))
            ret = OPENSSLFunc(SSL_read)(io->conn->ctrlSsl,dd,1);
        else
#endif
            ret = meSocketRead(io->conn->ctrlSck,(char *) dd,1,0);
        if(ret <= 0)
        {
#if MEOPT_OPENSSL
            if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
            {
                if(((err = OPENSSLFunc(SSL_get_error)(io->conn->ctrlSsl,ret)) == SSL_ERROR_SYSCALL) || (err == SSL_ERROR_SSL))
                    io->conn->urlFlags &= ~meSOCKFLG_CTRL_SHUTDOWN;
            }
            else
#endif
                err = (ret == 0) ? 0:meSocketGetError();
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to read FTP control reply - %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
            io->conn->urlFlags |= meSOCKFLG_CTRL_NO_QUIT;
            meSockClose(io,1);
            return -1;
        }
        if((cc=*dd) == '\n')
            break;
        if((cc != '\r') && (--ll > 0))
            dd++;
    }
    *dd = '\0';
    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,buff);
    return meSOCK_BUFF_SIZE-ll;
}

meInt
meSockFtpReadReply(meIo *io, meUByte *buff)
{
    meInt ret;

    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) "FTP Reply:");
    if(meSockControlReadLine(io,buff) < 4)
        return ftpERROR;

    ret = buff[0] - '0';
    if(buff[3] == '-')
    {
        /* multi-line reply */
        meUByte c0,c1,c2;
        c0 = buff[0];
        c1 = buff[1];
        c2 = buff[2];
        do {
            if(meSockControlReadLine(io,buff) <= 0)
                return ftpERROR;
        } while((buff[0] != c0) || (buff[1] != c1) || (buff[2] != c2) || (buff[3] != ' '));
    }
    if((ret < ftpPOS_PRELIMIN) || (ret > ftpPOS_INTERMED))
        return ftpERROR;
    return ret;
}

meInt
meSockFtpCommand(meIo *io, meUByte *rbuff, char *fmt, ...)
{
    va_list ap;
    meInt ii, ret;

    va_start(ap,fmt);
    if((ii = vsnprintf((char *) rbuff,meSOCK_BUFF_SIZE-3,fmt,ap)) > meSOCK_BUFF_SIZE-3)
        ii = meSOCK_BUFF_SIZE-3;
    va_end(ap);
    if(io->urlOpts & (meSOCKOPT_LOG_DETAILS|meSOCKOPT_LOG_VERBOSE))
    {
        if(!strncmp((char *) rbuff,"PASS",4))
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "PASS XXXX");
        else
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,rbuff);
    }
    rbuff[ii++] = '\r';
    rbuff[ii++] = '\n';
    rbuff[ii]   = '\0';
#if MEOPT_OPENSSL
    if(io->conn->urlFlags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL))
        ret = OPENSSLFunc(SSL_write)(io->conn->ctrlSsl,rbuff,ii);
    else
#endif
        ret = meSocketWrite(io->conn->ctrlSck,(char *) rbuff,ii,0);
    if(ret <= 0)
    {
#if MEOPT_OPENSSL
        if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
        {
            if(((ii=OPENSSLFunc(SSL_get_error)(io->conn->ctrlSsl,ret)) == SSL_ERROR_SYSCALL) || (ii == SSL_ERROR_SSL))
                io->conn->urlFlags &= ~meSOCKFLG_CTRL_SHUTDOWN;
        }
        else
#endif
            ii = meSocketGetError();
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: FTP command write error %d,%d",ret,ii);
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
        }
#if MEOPT_OPENSSL
        if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
            meSockGetSSLErrors(io,rbuff);
#endif
        io->conn->urlFlags |= meSOCKFLG_CTRL_NO_QUIT;
        meSockClose(io,1);
        return -43;
    }
    return meSockFtpReadReply(io,rbuff);
}

meInt
meSockFtpGetDataChannel(meIo *io, meUByte *buff)
{
    struct sockaddr_in sa;
    int aai[4], ppi[2];
    meUByte *ss;

    if(((io->conn->urlFlags & meSOCKFLG_INUSE) != 0) || (io->conn->urlLen != -2))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: FTP data channel already created");
        return ftpERROR;
    }

    io->conn->urlFlags |= meSOCKFLG_INUSE;
    if(meSockFtpCommand(io,buff,"PASV") != ftpPOS_COMPLETE)
        return ftpERROR;

    if(((ss=(meUByte *) strchr((char *) buff,'(')) == NULL) || (sscanf((char *) ss,"(%d,%d,%d,%d,%d,%d)",aai,aai+1,aai+2,aai+3,ppi,ppi+1) != 6))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to extract PASSIVE address");
        return ftpERROR;
    }
    memset(&sa,0,sizeof(sa));
    sa.sin_family = AF_INET;
    ss = (meUByte *)&(sa.sin_addr);
    ss[0] = (meUByte) aai[0];
    ss[1] = (meUByte) aai[1];
    ss[2] = (meUByte) aai[2];
    ss[3] = (meUByte) aai[3];
    ss = (meUByte *)&(sa.sin_port);
    ss[0] = (meUByte) ppi[0];
    ss[1] = (meUByte) ppi[1];

    /* only open and connect the plain socket at this stage, all SSL setup must be done after the sending of the command */
    if((io->conn->sck = meSocketOpen(AF_INET,SOCK_STREAM,IPPROTO_TCP)) == meBadSocket)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            sprintf((char *) buff,"meSock Error: Failed to open data channel - Error %d",meSocketGetError());
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
        }
        return ftpERROR;
    }
    if(meSocketConnect(io->conn->sck,(struct sockaddr*) &sa,sizeof(sa)) != 0)
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
        {
            sprintf((char *) buff,"meSock Error: Failed to connect data channel - Error %d",meSocketGetError());
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
        }
        return ftpERROR;
    }
    return 1;
}


meInt
meSockFtpConnectData(meIo *io, meUByte *buff)
{
    if(((io->conn->urlFlags & meSOCKFLG_INUSE) == 0) || (io->conn->urlLen != -2))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Data channel not created");
        return ftpERROR;
    }
#if MEOPT_OPENSSL
    if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
    {
        SSL_SESSION *ssn;
        meInt ret,err;
        if((io->conn->ssl=OPENSSLFunc(SSL_new)(meSockCtx)) == NULL)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create new data SSL");
            meSockClose(io,1);
            return -12;
        }
        /*Bind the data socket to the SSL structure */
        if((ret = OPENSSLFunc(SSL_set_fd)(io->conn->ssl,(int) io->conn->sck)) <= 0)
        {
            err = OPENSSLFunc(SSL_get_error)(io->conn->ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set data SSL fd - error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
            meSockGetSSLErrors(io,buff);
            meSockClose(io,1);
            return -15;
        }
        /* Get the SSL session from the control to setup the data connection */
        if((ssn = OPENSSLFunc(SSL_get_session)(io->conn->ctrlSsl)) == NULL)
        {
            err = OPENSSLFunc(SSL_get_error)(io->conn->ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to get control SSL session");
            meSockGetSSLErrors(io,buff);
            meSockClose(io,1);
            return -15;
        }
        if((ret = OPENSSLFunc(SSL_set_session)(io->conn->ssl,ssn)) <= 0)
        {
            err = OPENSSLFunc(SSL_get_error)(io->conn->ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set data SSL session - error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
            meSockGetSSLErrors(io,buff);
            meSockClose(io,1);
            return -15;
        }
        /* Connect data to the server, SSL layer. */
        if((ret=OPENSSLFunc(SSL_connect)(io->conn->ssl)) <= 0)
        {
            err = OPENSSLFunc(SSL_get_error)(io->conn->ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect data SSL - error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
            }
            meSockGetSSLErrors(io,buff);
            meSockClose(io,1);
            return -17;
        }
        io->conn->urlFlags |= meSOCKFLG_SHUTDOWN;
    }
#endif
    io->conn->urlLen = -1;
    return 1;
}

meInt
meSockFtpOpen(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *user, meUByte *pass, meUByte *rbuff)
{
    meInt ret, err;
    meSOCKET sck;
#if MEOPT_OPENSSL
    SSL *ssl;
#endif
    if(meSockSetup(io,flags) < 0)
        return -1;
    
    flags |= (meSOCKFLG_CTRL_INUSE|meSOCKFLG_CLOSE);
    if(!port)
        port = (flags & meSOCKFLG_USE_SSL) ? 990:21;
    if(meSockConnectGet(io,flags,host,port,user) < 0)
        return -1;

    if(meSockIsInUse(io) && ((io->conn->urlPrt != port) || (io->conn->urlLen != -2) || ((sck=io->conn->ctrlSck) == meBadSocket) ||
                             ((io->conn->urlFlags & (meSOCKFLG_INUSE|meSOCKFLG_CTRL_INUSE)) != meSOCKFLG_CTRL_INUSE) ||
                             (!(flags & meSOCKFLG_EXPLICIT_SSL) && ((io->conn->urlFlags & meSOCKFLG_USE_SSL) != (flags & meSOCKFLG_USE_SSL))) ||
                             strcmp((char *) io->conn->urlHst,(char *) host) || strcmp((char *) io->conn->urlUsr,((user == NULL) ? "":(char *) user))))
        meSockClose(io,1);
    io->conn->urlLen = -2;
    io->conn->chkLen = 0;
    io->conn->chkState = 0;
    io->conn->timeout = meSOCKET_TIMEOUT;
    if(meSockIsInUse(io))
    {
        meSockLogConnect(io,"Reusing","");
        io->conn->urlFlags = (io->conn->urlFlags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL|meSOCKFLG_CTRL_SHUTDOWN)) | (flags & ~(meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL));
#if MEOPT_OPENSSL
        ssl = io->conn->ctrlSsl;
#else
    }
    else if(flags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL))
    {
        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: FTPS not supported in this build");
        return -24;
#endif
    }
    else
    {
        struct sockaddr_in sa;
        struct hostent *hp;

        io->conn->urlHome = NULL;
        io->conn->sck = meBadSocket;
        io->conn->ctrlSck = meBadSocket;
#if MEOPT_OPENSSL
        io->conn->ssl = NULL;
        io->conn->ctrlSsl = NULL;
#endif
        io->conn->urlPrt = -1;
#if MEOPT_OPENSSL
        if(flags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL))
            OPENSSLFunc(ERR_clear_error)();
#endif
        if(io->urlOpts & meSOCKOPT_LOG_STATUS)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"Connecting to %s:%d",host,port);
            ffSUrlLogger(io,meSOCKOPT_LOG_STATUS,rbuff);
        }
        if(((hp = gethostbyname((char *) host)) == NULL) ||
           (hp->h_length > ((int) sizeof(struct in_addr))) ||
           (hp->h_addrtype != AF_INET))
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to get host [%s] - error %d",host,(hp == NULL) ? meSocketGetError():-1);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            return -11;
        }
        memset(&sa,0,sizeof(sa));
        sa.sin_family = AF_INET;
        memcpy(&sa.sin_addr.s_addr,hp->h_addr,hp->h_length);
        sa.sin_port = htons(port);

#if MEOPT_OPENSSL
        if(flags & meSOCKFLG_USE_SSL)
        {
            if((ssl=OPENSSLFunc(SSL_new)(meSockCtx)) == NULL)
            {
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to created new control SSL");
                return -12;
            }
            io->conn->ctrlSsl = ssl;

            meSockHostnameGetSni((char *) host,(char *) ffbuf);
            if(!meSockIsValidIpAddress((char *) ffbuf))
            {
                // SSL_set_tlsext_host_name(ssl,ffbuf);
                long rc = OPENSSLFunc(SSL_ctrl)(ssl,SSL_CTRL_SET_TLSEXT_HOSTNAME,TLSEXT_NAMETYPE_host_name,(void *) ffbuf);
                if(rc == 0)
                {
                    OPENSSLFunc(SSL_free)(ssl);
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to set control TLS server-name indication");
                    return -13;
                }
            }
        }
#endif
        if((sck=meSocketOpen(AF_INET,SOCK_STREAM,IPPROTO_TCP)) == meBadSocket)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create control socket");
#if MEOPT_OPENSSL
            if(flags & meSOCKFLG_USE_SSL)
                OPENSSLFunc(SSL_free)(ssl);
#endif
            return -14;
        }
        if(timeoutSnd > 0)
        {
#ifdef _WIN32
            DWORD to=timeoutSnd;
#else
            struct timeval to;
            to.tv_sec = timeoutSnd;
            to.tv_usec = 0;
#endif
            if((ret=setsockopt(sck,SOL_SOCKET,SO_SNDTIMEO,(char *) &to,sizeof(to))) < 0)
            {
                if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Warning: Failed to set send timeout - error %d,%d",ret,meSocketGetError());
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,rbuff);
                }
            }
        }
        if(timeoutRcv > 0)
        {
#ifdef _WIN32
            DWORD to=timeoutRcv;
#else
            struct timeval to;
            to.tv_sec = timeoutRcv;
            to.tv_usec = 0;
#endif
            if((ret=setsockopt(sck,SOL_SOCKET,SO_RCVTIMEO,(char *) &to,sizeof(to))) < 0)
            {
                if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Warning: Failed to set recv timeout - error %d,%d",ret,meSocketGetError());
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,rbuff);
                }
            }
        }
        io->conn->ctrlSck = sck;
        io->conn->urlFlags = (flags & ~meSOCKFLG_EXPLICIT_SSL);

#if MEOPT_OPENSSL
        /*Bind the socket to the SSL structure*/
        if((flags & meSOCKFLG_USE_SSL) && ((ret = OPENSSLFunc(SSL_set_fd)(ssl,(int) sck)) < 1))
        {
            err = OPENSSLFunc(SSL_get_error)(ssl,ret);
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set control SSL fd - error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            meSockGetSSLErrors(io,rbuff);
            meSockClose(io,1);
            return -15;
        }
#endif
        /* Connect to the server, TCP/IP layer,*/
        if((err=meSocketConnect(sck,(struct sockaddr*) &sa,sizeof(sa))) != 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect control socket - error #%d",meSocketGetError());
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            meSockClose(io,1);
            return -16;
        }

#if MEOPT_OPENSSL
        if(flags & meSOCKFLG_USE_SSL)
        {
            /*Connect to the server, SSL layer.*/
            if((ret=OPENSSLFunc(SSL_connect)(ssl)) < 1)
            {
                err = OPENSSLFunc(SSL_get_error)(ssl,ret);
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect control SSL - error %d,%d",ret,err);
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
                }
                meSockGetSSLErrors(io,rbuff);
                meSockClose(io,1);
                return -17;
            }

            /*Print out connection details*/
            if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"FTP control SSL connected on socket %x, version: %s, cipher: %s",(unsigned int) sck,OPENSSLFunc(SSL_get_version)(ssl),
                         OPENSSLFunc(SSL_CIPHER_get_name)(OPENSSLFunc(SSL_get_current_cipher)(ssl)));
                ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,rbuff);
            }
            if(!meSockCheckCertificate(io,(char *) ffbuf,rbuff))
            {
                meSockClose(io,1);
                return -18;
            }
            io->conn->urlFlags |= meSOCKFLG_CTRL_SHUTDOWN;
        }
        else
#endif
            if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"FTP control connected on socket %x",(unsigned int) sck);
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,rbuff);
        }
        /* get the initial message */
        if(meSockFtpReadReply(io,rbuff) != ftpPOS_COMPLETE)
        {
            meSockClose(io,1);
            return -31;
        }
        if((flags & (meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL)) == meSOCKFLG_EXPLICIT_SSL)
        {
#if MEOPT_OPENSSL
            if(meSockFtpCommand(io,rbuff,"AUTH TLS") == ftpPOS_COMPLETE)
            {
                if((ssl=OPENSSLFunc(SSL_new)(meSockCtx)) == NULL)
                {
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create new control SSL");
                    return -12;
                }
                io->conn->ctrlSsl = ssl;

                meSockHostnameGetSni((char *) host,(char *) ffbuf);
                if(!meSockIsValidIpAddress((char *) ffbuf))
                {
                    // SSL_set_tlsext_host_name(ssl,ffbuf);
                    long rc = OPENSSLFunc(SSL_ctrl)(ssl,SSL_CTRL_SET_TLSEXT_HOSTNAME,TLSEXT_NAMETYPE_host_name,(void *) ffbuf);
                    if(rc == 0)
                    {
                        OPENSSLFunc(SSL_free)(ssl);
                        if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                            ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to set control TLS server-name indication");
                        return -13;
                    }
                }
                /*Bind the socket to the SSL structure*/
                if((ret = OPENSSLFunc(SSL_set_fd)(ssl,(int) sck)) < 1)
                {
                    err = OPENSSLFunc(SSL_get_error)(ssl,ret);
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    {
                        snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to set control SSL fd - error %d,%d",ret,err);
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
                    }
                    meSockGetSSLErrors(io,rbuff);
                    meSockClose(io,1);
                    return -15;
                }
                if((ret=OPENSSLFunc(SSL_connect)(ssl)) < 1)
                {
                    err = OPENSSLFunc(SSL_get_error)(ssl,ret);
                    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    {
                        snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect control SSL - error %d,%d",ret,err);
                        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
                    }
                    meSockGetSSLErrors(io,rbuff);
                    meSockClose(io,1);
                    return -17;
                }
                /*Print out connection details*/
                if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"Control SSL connected on socket %x, version: %s, cipher: %s",(unsigned int) sck,OPENSSLFunc(SSL_get_version)(ssl),
                             OPENSSLFunc(SSL_CIPHER_get_name)(OPENSSLFunc(SSL_get_current_cipher)(ssl)));
                    ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,rbuff);
                }
                if(!meSockCheckCertificate(io,(char *) ffbuf,rbuff))
                {
                    meSockClose(io,1);
                    return -18;
                }
                io->conn->urlFlags |= meSOCKFLG_EXPLICIT_SSL|meSOCKFLG_CTRL_SHUTDOWN;
                meSockFtpCommand(io,rbuff,"PBSZ 0");
                if(meSockFtpCommand(io,rbuff,"PROT P") == ftpPOS_COMPLETE)
                    io->conn->urlFlags |= meSOCKFLG_USE_SSL;
                else
                    /* Always report this warning as this could be a security issue */
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSockFtp Warning: Server refused data protection");
            }
            else
#endif
            {
#if MEOPT_OPENSSL
                /* Always report this warning as this could be a security issue */
                ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: Server does not support explicit TLS");
#else
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: FTP SSL not supported in this build");
#endif
                io->conn->urlFlags &= ~meSOCKFLG_EXPLICIT_SSL;
            }
        }
        if((ret=meSockFtpCommand(io,rbuff,"USER %s",(user == NULL) ? "anonymous":(char *) user)) == ftpPOS_INTERMED)
        {
            if(meSockFtpCommand(io,rbuff,"PASS %s",(pass == NULL) ? "ftp@example.com":(char *) pass) != ftpPOS_COMPLETE)
            {
                if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                    ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to login");
                meSockClose(io,1);
                return -33;
            }
        }
        else if(ret != ftpPOS_COMPLETE)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to send USER command");
            meSockClose(io,1);
            return -32;
        }
        else if(pass != NULL)
            /* Always report this warning as it could be a security breach */
            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: User password not required");

        if(meSockFtpCommand(io,rbuff,"TYPE I") != ftpPOS_COMPLETE)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to make connection binary");
            meSockClose(io,1);
            return -34;
        }
        io->conn->urlPrt = port;
        strncpy((char *) io->conn->urlHst,(char *) host,meSOCK_HOST_SIZE-1);
        io->conn->urlHst[meSOCK_HOST_SIZE-1] = '\0';
        if(user != NULL)
        {
            strncpy((char *) io->conn->urlUsr,(char *) user,meSOCK_USER_SIZE-1);
            io->conn->urlUsr[meSOCK_USER_SIZE-1] = '\0';
        }
        else
            io->conn->urlUsr[0] = '\0';
        meSockLogConnect(io,"New","");
        if(meSockFtpCommand(io,rbuff,"PWD") == ftpPOS_COMPLETE)
        {
            char *hs, *he;
            if(((hs = strchr((char *) rbuff,'"')) != NULL) && ((he = strchr(++hs,'"')) != NULL))
            {
                if(he[-1] == '/')
                    he[-1] = '\0';
                else
                    he[0] =  '\0';
                if(hs[0] != '\0')
                    io->conn->urlHome = (meUByte *) meStrdup((meUByte *) hs);
            }
        }
    }
    return 1;
}

meInt
meSockDictReadReply(meIo *io, meUByte *buff)
{
    meInt ret;

    if(meSockReadLine(io,buff+12) < 0)
        return ftpERROR;
    ret = atoi((char *) buff+12);
    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
    {
        memcpy(buff,"Dict Reply: ",12);
        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,buff);
    }
    return ret;
}

meInt
meSockDictOpen(meIo *io, meUShort flags, meUByte *host, meInt port, meUByte *dict, meUByte *word, meUByte *rbuff)
{
    meUByte *ss=ffbuf;
    meInt ret, err, ll, inUse;
    meSOCKET sck;
    
    if(meSockSetup(io,flags) < 0)
        return -1;
    
    flags = (flags & ~(meSOCKFLG_USE_SSL|meSOCKFLG_EXPLICIT_SSL|meSOCKFLG_CTRL_INUSE)) | (meSOCKFLG_INUSE|meSOCKFLG_DICT);
    if(!port)
        port = 2628;
    if(meSockConnectGet(io,flags,host,port,NULL) < 0)
        return -1;

    if(meSockIsInUse(io) && (((io->conn->urlFlags & (meSOCKFLG_CLOSE|meSOCKFLG_DICT|meSOCKFLG_CTRL_INUSE)) != (meSOCKFLG_DICT|meSOCKFLG_CTRL_INUSE)) || (io->conn->urlPrt != port) || 
                             (io->conn->urlLen < 0) || ((sck=io->conn->sck) == meBadSocket) || strcmp((char *) io->conn->urlHst,(char *) host)))
        meSockClose(io,1);
    io->conn->urlLen = -1;
    io->conn->chkLen = 0;
    io->conn->chkState = 0;
    io->conn->timeout = meSOCKET_TIMEOUT;
    if((inUse=meSockIsInUse(io)))
        io->conn->urlFlags = (io->conn->urlFlags & meSOCKFLG_CTRL_SHUTDOWN) | flags;
    else
    {
        struct sockaddr_in sa;
        struct hostent *hp;

        io->conn->urlHome = NULL;
        io->conn->sck = meBadSocket;
        io->conn->ctrlSck = meBadSocket;
#if MEOPT_OPENSSL
        io->conn->ssl = NULL;
        io->conn->ctrlSsl = NULL;
#endif
        io->conn->urlPrt = -1;
        if(io->urlOpts & meSOCKOPT_LOG_STATUS)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"Connecting to %s:%d",host,port);
            ffSUrlLogger(io,meSOCKOPT_LOG_STATUS,rbuff);
        }
        if(((hp = gethostbyname((char *) host)) == NULL) ||
           (hp->h_length > ((int) sizeof(struct in_addr))) ||
           (hp->h_addrtype != AF_INET))
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to get host [%s] - error %d",host,(hp == NULL) ? meSocketGetError():-1);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            return -11;
        }
        memset(&sa,0,sizeof(sa));
        sa.sin_family = AF_INET;
        memcpy(&sa.sin_addr.s_addr,hp->h_addr,hp->h_length);
        sa.sin_port = htons(port);

        if((sck=meSocketOpen(AF_INET,SOCK_STREAM,IPPROTO_TCP)) == meBadSocket)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,(meUByte *) "meSock Error: Failed to create socket");
            return -14;
        }
        io->conn->sck = sck;
        io->conn->urlFlags = flags;
        if(timeoutSnd > 0)
        {
#ifdef _WIN32
            DWORD to=timeoutSnd;
#else
            struct timeval to;
            to.tv_sec = timeoutSnd;
            to.tv_usec = 0;
#endif
            if((ret=setsockopt(sck,SOL_SOCKET,SO_SNDTIMEO,(char *) &to,sizeof(to))) < 0)
            {
                if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Warning: Failed to set send timeout %d,%d",ret,meSocketGetError());
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,rbuff);
                }
            }
        }
        if(timeoutRcv > 0)
        {
#ifdef _WIN32
            DWORD to=timeoutRcv;
#else
            struct timeval to;
            to.tv_sec = timeoutRcv;
            to.tv_usec = 0;
#endif
            if((ret=setsockopt(sck,SOL_SOCKET,SO_RCVTIMEO,(char *) &to,sizeof(to))) < 0)
            {
                if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                {
                    snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Warning: Failed to set recv timeout %d,%d",ret,meSocketGetError());
                    ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,rbuff);
                }
            }
        }
        /* Connect to the server, TCP/IP layer,*/
        if(meSocketConnect(sck,(struct sockaddr*) &sa,sizeof(sa)) != 0)
        {
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Failed to connect socket - error %d",meSocketGetError());
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            meSockClose(io,1);
            return -16;
        }
        if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
        {
            snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"Connected on socket %x",(unsigned int) sck);
            ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,rbuff);
        }
        if(meSockDictReadReply(io,rbuff) != 220)
        {
            meSockClose(io,1);
            return -17;
        }
        strncpy((char *) io->conn->urlHst,(char *) host,meSOCK_HOST_SIZE-1);
        io->conn->urlHst[meSOCK_HOST_SIZE-1] = '\0';
        io->conn->urlPrt = port;
        meSockLogConnect(io,"New","");
        meStrcpy((char *) ss,"CLIENT " ME_FULLNAME " " meVERSION_CODE "\r\n");
        ss += meStrlen(ss);
    }
    ss += sprintf((char *) ss,"DEFINE %s %s\r\n",((dict == NULL) ? "!":(char *) dict),word);
    if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
    {
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "Dict Request:");
        ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,ffbuf);
    }
    ll = (meInt) (ss-ffbuf);
    ss = ffbuf;
    for(;;)
    {
        ret = meSocketWrite(sck,(char *) ss,ll,0);
        if(ret <= 0)
        {
            err = meSocketGetError();
#ifndef _WIN32
            if(err == EPIPE)
            {
                if(io->urlOpts & meSOCKOPT_LOG_DETAILS)
                    ffSUrlLogger(io,meSOCKOPT_LOG_DETAILS,(meUByte *) "meSock Info: Closing connection as server shutdown");
                meSockClose(io,1);
                return meSockDictOpen(io,flags,host,port,dict,word,rbuff);
            }
#endif
            if(io->urlOpts & meSOCKOPT_LOG_ERROR)
            {
                snprintf((char *) rbuff,meSOCK_BUFF_SIZE,"meSock Error: Dict define write error %d,%d",ret,err);
                ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,rbuff);
            }
            meSockClose(io,1);
            return -20;
        }
        if((ll -= ret) <= 0)
            break;
        ss += ret;
    }
    /* get the initial message */
    if(!inUse && (meSockDictReadReply(io,rbuff) != 250))
    {
        meSockClose(io,1);
        return -21;
    }
    if(meSockDictReadReply(io,rbuff) != 150)
    {
        meSockClose(io,1);
        return -31;
    }
    return 1;
}


/* Removes the chunk framing from the len bytes at bb in place, returns the data left at bb or a negative error. The state
 * is kept in the connection so a size line or terminator may be split across reads. */
static meInt
meSockChunkDecode(meConnect *cn, meUByte *bb, meInt len)
{
    meUByte *ss=bb, *se=bb+len, *dd=bb, cc;
    meInt ll;
    
    while(ss < se)
    {
        if(cn->chkState == meCHK_DATA)
        {
            if((ll = (meInt) (se-ss)) > cn->chkLen)
                ll = cn->chkLen;
            if(dd != ss)
                memmove(dd,ss,ll);
            dd += ll;
            ss += ll;
            if((cn->chkLen -= ll) == 0)
                cn->chkState = meCHK_CR;
            continue;
        }
        cc = *ss++;
        switch(cn->chkState)
        {
        case meCHK_SIZE:
            if(((cc >= '0') && (cc <= '9')) || (((cc|0x20) >= 'a') && ((cc|0x20) <= 'f')))
            {
                if(cn->chkLen < 0)
                    cn->chkLen = 0;
                else if(cn->chkLen > 0x07ffffff)
                    return -7;
                cn->chkLen = (cn->chkLen << 4) | ((cc <= '9') ? (cc - '0'):((cc|0x20) - 'a' + 10));
            }
            else if(cn->chkLen < 0)
                return -5;
            else if(cc == '\n')
                cn->chkState = (cn->chkLen) ? meCHK_DATA:meCHK_TRAIL;
            else if((cc == ';') || (cc == '\r') || (cc == ' ') || (cc == '\t'))
                cn->chkState = meCHK_EXT;
            else
                return -4;
            break;
        case meCHK_EXT:
            if(cc == '\n')
                cn->chkState = (cn->chkLen) ? meCHK_DATA:meCHK_TRAIL;
            break;
        case meCHK_CR:
            if(cc == '\r')
            {
                cn->chkState = meCHK_LF;
                break;
            }
            /* no break - a bare LF is accepted */
        case meCHK_LF:
            if(cc != '\n')
                return -9;
            cn->chkState = meCHK_SIZE;
            cn->chkLen = -1;
            break;
        case meCHK_TRAIL:
            if(cc == '\n')
            {
                if(cn->chkLen == 0)
                {
                    cn->chkState = meCHK_DONE;
                    cn->urlLen = 0;
                }
                cn->chkLen = 0;
            }
            else if(cc != '\r')
                cn->chkLen++;
            break;
        default:
            /* bytes after the body, the connection is out of step */
            cn->urlFlags |= meSOCKFLG_CLOSE;
            ss = se;
        }
    }
    return (meInt) (dd-bb);
}

/* Logs a body read failure, ll, ret and err from the failed read, and closes the connection. Returns -1 */
static meInt
meSockBodyFail(meIo *io, meUByte *buff, meInt ll, meInt ret, int err)
{
    meConnect *cn=io->conn;
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Read failure - %d,%d,%d",ll,ret,err);
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
    }
#if MEOPT_OPENSSL
    if(cn->urlFlags & meSOCKFLG_USE_SSL)
    {
        if((err == SSL_ERROR_SYSCALL) || (err == SSL_ERROR_SSL))
            cn->urlFlags &= ~meSOCKFLG_SHUTDOWN;
        meSockGetSSLErrors(io,buff);
    }
#endif
    cn->urlFlags |= meSOCKFLG_CLOSE;
    return -1;
}

/* Reads up to sz bytes of body data to buff+offs without waiting. Returns the count, 0 at the end, a meSOCKRET_WANT_* or -1 on a
 * failure, which closes the connection. A block holding only chunk framing is decoded and the next read tried. */
meInt
meSockBodyRead(meIo *io, int sz, meUByte *buff, int offs, int *err)
{
    meConnect *cn=io->conn;
    meInt ll=0, ret;

    if(cn->chkState)
    {
        for(;;)
        {
            if(cn->chkState == meCHK_DONE)
            {
                if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                    ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) "meSock Verbose: Got data stream end");
                return 0;
            }
            if((ret = meSockRecv(io,buff+offs,sz,err)) < -1)
                return ret;
            if(ret <= 0)
            {
                ll = -3;
                break;
            }
            if((ret = meSockChunkDecode(cn,buff+offs,ret)) < 0)
            {
                ll = ret;
                break;
            }
            if(ret > 0)
                return ret;
        }
    }
    else
    {
        /* an http Content-Length body, urlLen counts down */
        int http=!(cn->urlFlags & (meSOCKFLG_CTRL_INUSE|meSOCKFLG_DICT));
        if(http && (cn->urlLen >= 0))
        {
            if(cn->urlLen == 0)
                return 0;
            if(sz > cn->urlLen)
                sz = cn->urlLen;
        }
        if((ret = meSockRecv(io,buff+offs,sz,err)) > 0)
        {
            if(http && (cn->urlLen > 0))
                cn->urlLen -= ret;
            else if(cn->urlFlags & meSOCKFLG_DICT)
            {
                /* almost certainly the end of the definition is at the end of the buffer, this is a line starting with 250 */
                meUByte *ss;
                buff[offs+ret] = '\0';
                if((ss=meStrstr(buff,"\n250 ")) != NULL)
                {
                    ss++;
                    ret = (meInt) (ss-buff);
                    if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                    {
                        if(ret > 12)
                        {
                            meUByte bs[12];
                            memcpy(bs,ss-12,12);
                            memcpy(ss-12,"Dict Reply: ",12);
                            ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,ss-12);
                            memcpy(ss-12,bs,12);
                        }
                        else
                            ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,ss);
                    }
                    ret -= offs;
                    cn->urlLen = 0;
                    io->length = -2;
                }
            }
            return ret;
        }
        if(ret < -1)
            return ret;
        if((ret == 0) && (cn->urlLen == -1))
        {
            /* Conent-lenth not returned and we've likely hit the correct end of the data - return 0 */
            if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) "meSock Verbose: Got data stream end");
            cn->urlLen = -2;
            return 0;
        }
    }
    return meSockBodyFail(io,buff,ll,ret,*err);
}

/* Returns 1 if the wait for want on io's connection is over without waiting. The async driver checks this when a wait times out
 * as the data may have come in time but not been serviced while ME was busy. A WANT is only returned once any buffered data has
 * been read, so only the socket needs checking */
int
meSockReady(meIo *io, int want)
{
    meConnect *cn=io->conn;
    return ((cn != NULL) && (cn->sck != meBadSocket) && (meSockWait(cn->sck,(want == meSOCKRET_WANT_WRITE),-1) > 0));
}

/* The sync body read, waits on a non-blocking connection. A blocking one (ftp, dict) would block only on its SO_RCVTIMEO, an
 * error */
int
meSockRead(meIo *io, int sz, meUByte *buff, int offs)
{
    meInt ret;
    int err=0;
    while((ret = meSockBodyRead(io,sz,buff,offs,&err)) < -1)
    {
        if(!(io->conn->urlFlags & meSOCKFLG_NONBLOCK) || (meSockWaitFor(io,io->conn->sck,ret,meSockDeadline(ret),&err) < 0))
            return meSockBodyFail(io,buff,0,ret,err);
    }
    return ret;
}

int
meSockWrite(meIo *io, int sz, meUByte *buff, int offs)
{
    int err,ret;

#if MEOPT_OPENSSL
    if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
    {
        for(;;)
        {
            if((ret = OPENSSLFunc(SSL_write)(io->conn->ssl,buff+offs,sz)) <= 0)
                break;
            if((sz -= ret) <= 0)
                return 1;
            offs += ret;
        }
        if(((err=OPENSSLFunc(SSL_get_error)(io->conn->ssl,ret)) == SSL_ERROR_SYSCALL) || (err == SSL_ERROR_SSL))
            io->conn->urlFlags &= ~meSOCKFLG_SHUTDOWN;
    }
    else
#endif
    {
        for(;;)
        {
            if((ret = meSocketWrite(io->conn->sck,(char *) (buff+offs),sz,0)) <= 0)
                break;
            if((sz -= ret) <= 0)
                return 1;
            offs += ret;
        }
        err = meSocketGetError();
    }
    if(io->urlOpts & meSOCKOPT_LOG_ERROR)
    {
        snprintf((char *) buff,meSOCK_BUFF_SIZE,"meSock Error: Write failure - %d,%d",ret,err);
        ffSUrlLogger(io,meSOCKOPT_LOG_ERROR,buff);
    }
#if MEOPT_OPENSSL
    if(io->conn->urlFlags & meSOCKFLG_USE_SSL)
        meSockGetSSLErrors(io,buff);
#endif
    io->conn->urlFlags |= meSOCKFLG_CLOSE;
    return -1;
}

int
meSockClose(meIo *io, int force)
{
    if(meSockIsInUse(io))
    {
        if(!force && ((io->conn->urlFlags & meSOCKFLG_CLOSE) == 0))
            return 1;
        if((force || !(io->conn->urlFlags & meSOCKFLG_CTRL_INUSE)) && (io->conn->urlPrt != -1))
            meSockLogConnect(io,"Closing",meSockCloseWhy);
#if MEOPT_OPENSSL
        if(io->conn->ssl != NULL)
        {
            if(io->conn->urlFlags & meSOCKFLG_SHUTDOWN)
            {
                int err = OPENSSLFunc(SSL_shutdown)(io->conn->ssl);
                /* a non-blocking socket that cannot take the close notify now is closed without it */
                if((err < 0) && (!(io->conn->urlFlags & meSOCKFLG_NONBLOCK) ||
                                 (((err = OPENSSLFunc(SSL_get_error)(io->conn->ssl,err)) != SSL_ERROR_WANT_WRITE) && (err != SSL_ERROR_WANT_READ))))
                {
                    if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                        ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: SSL shutdown failed");
                }
                /* do not need to call SSL_shutdown again if err == 0 as we are closing the socket */
                else if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                    ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) ((err == 1) ? "meSock Debug: SSL connection fully closed":"meSock Debug: SSL connection closing"));
            }
            OPENSSLFunc(SSL_free)(io->conn->ssl);
            io->conn->ssl = NULL;
        }
#endif
        if(io->conn->sck != meBadSocket)
        {
            if(io->conn->urlFlags & meSOCKFLG_DICT)
            {
                if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                    ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) "Dict Request: QUIT");
                if(meSocketWrite(io->conn->sck,"QUIT\r\n",6,0) == 6)
                {
                    meUByte buff[meSOCK_BUFF_SIZE];
                    meSockDictReadReply(io,buff);
                }
            }
            meSocketClose(io->conn->sck);
            io->conn->sck = meBadSocket;
        }
        if(io->conn->urlFlags & meSOCKFLG_CTRL_INUSE)
        {
            if(!force)
            {
                io->conn->urlFlags &= ~(meSOCKFLG_INUSE|meSOCKFLG_SHUTDOWN);
                io->conn->urlLen = -2;
                return 1;
            }
            if(!(io->conn->urlFlags & meSOCKFLG_CTRL_NO_QUIT))
            {
                meUByte buff[meSOCK_BUFF_SIZE];
                meSockFtpCommand(io,buff,"QUIT");
            }
#if MEOPT_OPENSSL
            if(io->conn->ctrlSsl != NULL)
            {
                if(io->conn->urlFlags & meSOCKFLG_CTRL_SHUTDOWN)
                {
                    int err = OPENSSLFunc(SSL_shutdown)(io->conn->ctrlSsl);
                    if(err < 0)
                    {
                        if(io->urlOpts & meSOCKOPT_LOG_WARNING)
                            ffSUrlLogger(io,meSOCKOPT_LOG_WARNING,(meUByte *) "meSock Warning: Control SSL shutdown failed");
                    }
                    /* do not need to call SSL_shutdown again if err == 0 as we are closing the socket */
                    else if(io->urlOpts & meSOCKOPT_LOG_VERBOSE)
                        ffSUrlLogger(io,meSOCKOPT_LOG_VERBOSE,(meUByte *) ((err == 1) ? "meSock Debug: Control SSL connection fully closed":"meSock Debug: Control SSL connection closing"));
                }
                OPENSSLFunc(SSL_free)(io->conn->ctrlSsl);
                io->conn->ctrlSsl = NULL;
            }
#endif
            if(io->conn->ctrlSck != meBadSocket)
            {
                meSocketClose(io->conn->ctrlSck);
                io->conn->ctrlSck = meBadSocket;
            }
            if(io->conn->urlHome != NULL)
            {
                free(io->conn->urlHome);
                io->conn->urlHome = NULL;
            }
        }
        if(io->conn->rbuf != NULL)
        {
            meFree(io->conn->rbuf);
            io->conn->rbuf = NULL;
        }
        io->conn->rbufSize = io->conn->rbufPos = io->conn->rbufLen = 0;
        io->conn->chkState = 0;
        io->conn->urlFlags = 0;
    }
    return 0;
}


void
meSockEnd()
{
#if MEOPT_OPENSSL
    if(meSockCtx != NULL)
    {
        OPENSSLFunc(SSL_CTX_free)(meSockCtx);
        meSockCtx = NULL;
    }
#endif
#ifdef _WIN32
    if(meSockHasInit)
    {
        WSACleanup();
        meSockHasInit = 0;
    }
#endif
}

#endif
