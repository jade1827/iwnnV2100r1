/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_sys.c
 *
 *  @brief  Wnn Framework Core システム関数ラッピング系処理
 *
 */
/***********************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#ifdef WIN32
#include <direct.h>
#endif /* WIN32 */
#include <sys/stat.h>
#include <errno.h>

#include "wfc_lib.h"
#include "wfc_common.h"

static WFC_ALLOCATOR_MALLOC_IF wfc_sys_get_allocator_malloc_func(void* ptr);
static WFC_ALLOCATOR_FREE_IF wfc_sys_get_allocator_free_func(void* ptr);
/****************************************************************************/
/*                              extern 宣言                                 */
/****************************************************************************/


/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                               公開関数                                   */
/****************************************************************************/


/****************************************************************************/
/*                             内部公開関数                                 */
/****************************************************************************/
/**
 * @brief wfc_sys_memset関数
 *
 * @param[in,out]    *s    記憶対象
 * @param[in]        c     文字
 * @param[in]        n     文字数
 *
 * @retval    戻り値無し
 *
 */
extern WFC_VOID wfc_sys_memset(WFC_VOID *s, WFC_UINT8 c, WFC_UINT32 n) {
    memset(s, (int)c, n);
}


/**
 * @brief wfc_sys_memcpy関数
 *
 * @param[in,out]   *s1    複写先
 * @param[in]       *s2    複写元
 * @param[in]       n      複写バイト数
 *
 * @retval    複写先アドレス
 *
 */
extern WFC_VOID* wfc_sys_memcpy(WFC_VOID *s1, WFC_VOID *s2, WFC_UINT32 n) {
    return memcpy(s1, s2, n);
}


/**
 * @brief wfc_sys_memcmp関数
 *
 * @param[in,out]    *s1    比較元メモリブロック1
 * @param[in]        *s2    比較元メモリブロック2
 * @param[in]        n      比較バイト数
 *
 * @retval    >0    s1 > s2
 * @retval    =0    s1 = s2
 * @retval    <0    s1 < s2
 *
 */
extern WFC_INT32 wfc_sys_memcmp(const WFC_VOID *s1, const WFC_VOID *s2, WFC_UINT32 n) {
    return memcmp(s1, s2, n);
}


/**
 * @brief wfc_sys_malloc関数
 *
 * @param[in]    n                  領域のバイト数
 * @param[in]    *func_allocator    メモリアロケータ関数情報
 *
 * @retval    !=NULL    確保した領域の先頭ポインタ
 * @retval    NULL      確保失敗
 *
 */
extern WFC_VOID* wfc_sys_malloc(WFC_UINT32 n, WFC_FUNC_ALLOCATOR *func_allocator) {
    WFC_ALLOCATOR_MALLOC_IF func_ptr;

    if (n == 0) {
        return NULL;
    }

    if ((func_allocator != NULL) && (func_allocator->func_malloc != NULL)) {
        func_ptr = wfc_sys_get_allocator_malloc_func(func_allocator->func_malloc);
        return (*func_ptr)(n, func_allocator->alloc_info);
    }

    return malloc(n);
}


/**
 * @brief wfc_sys_free関数
 *
 * @param[in]    *ptr               解放する領域
 * @param[in]    *func_allocator    メモリアロケータ関数情報
 *
 * @retval    戻り値無し
 *
 */
extern WFC_VOID wfc_sys_free(WFC_VOID *ptr, WFC_FUNC_ALLOCATOR *func_allocator) {
    WFC_ALLOCATOR_FREE_IF func_ptr;

    if ((func_allocator != NULL) && (func_allocator->func_free != NULL)) {
        func_ptr = wfc_sys_get_allocator_free_func(func_allocator->func_free);
        (*func_ptr)(ptr, func_allocator->alloc_info);
    } else {
        free(ptr);
    }
}


/**
 * @brief wfc_sys_fopen関数
 *
 * @param[in]    **stream     ファイルポインタ
 * @param[in]    *filename    ファイル名
 * @param[in]    *mode        ファイル・オープンモード
 *
 * @retval    !=NULL    ファイルポインタ
 * @retval    NULL      ファイルオープン失敗
 *
 */
extern WFC_FILE* wfc_sys_fopen(WFC_FILE **stream, WFC_UINT8 *filename, const WFC_UINT8 *mode) {
    return (*stream = fopen((char*)filename, (const char*)mode));
}


/**
 * @brief wfc_sys_fseek関数
 *
 * @param[in]    *stream    ファイルポインタ
 * @param[in]    offset     移動量
 * @param[in]    origin     移動原点 (SEEK_SET:ファイル先頭位置, SEEK_CUR:ファイル現在位置, SEEK_END:ファイル終端位置)
 *
 * @retval    0        成功
 * @retval    0以外    ファイルオープン失敗
 *
 */
extern WFC_INT32 wfc_sys_fseek(WFC_FILE *stream, WFC_INT32 offset, WFC_INT32 origin) {
    int origin_fseek = SEEK_SET;
    switch(origin) {
    case WFC_SEEK_SET:
        origin_fseek = SEEK_SET;
        break;
    case WFC_SEEK_CUR:
        origin_fseek = SEEK_CUR;
        break;
    case WFC_SEEK_END:
        origin_fseek = SEEK_END;
        break;
    default:
        /* 何もしない */
        break;
    }
    return fseek(stream, offset, origin_fseek);
}


/**
 * @brief wfc_sys_ftell関数
 *
 * @param[in]    *stream    ファイルポインタ
 *
 * @retval    0     成功
 * @retval    -1    失敗
 *
 */
extern WFC_INT32 wfc_sys_ftell(WFC_FILE *stream) {
    return ftell(stream);
}


/**
 * @brief wfc_sys_fread関数
 *
 * @param[in]    *ptr       読み込む配列の格納元
 * @param[in]    size       要素１個の大きさ
 * @param[in]    n          要素の個数
 * @param[in]    *stream    ファイルポインタ
 *
 * @retval    >=0    読み込み要素数
 * @retval    <0     失敗
 *
 */
extern WFC_INT32 wfc_sys_fread(WFC_VOID *ptr, WFC_INT32 size, WFC_INT32 n, WFC_FILE *stream) {
    return (WFC_INT32)fread(ptr, size, n, stream);
}


/**
 * @brief wfc_sys_fwrite関数
 *
 * @param[in]    *ptr       書き込む配列の格納元
 * @param[in]    size       要素１個の大きさ
 * @param[in]    n          要素の個数
 * @param[in]    *stream    ファイルポインタ
 *
 * @retval    >=0    書き込み要素数
 * @retval    <0     失敗
 *
 */
extern WFC_INT32 wfc_sys_fwrite(WFC_VOID *ptr, WFC_INT32 size, WFC_INT32 n, WFC_FILE *stream) {
    return (WFC_INT32)fwrite(ptr, size, n, stream);
}


/**
 * @brief wfc_sys_fclose関数
 *
 * @param[in]    *stream    ファイルポインタ
 *
 * @retval    戻り値無し
 *
 */
extern WFC_VOID wfc_sys_fclose(WFC_FILE *stream) {
    (void)fclose(stream);
}


/**
 * @brief wfc_sys_fgets関数
 *
 * @param[out]    *ptr       データ格納バッファポインタ
 * @param[in]     size       データ格納バッファサイズ
 * @param[in]     *stream    ファイルポインタ
 *
 * @retval    !=NULL    読み込んだ文字列へのポインタ
 * @retval    NULL      失敗
 *
 */
extern WFC_UINT8* wfc_sys_fgets(WFC_UINT8 *ptr, WFC_INT16 size, WFC_FILE *stream) {
    return (WFC_UINT8*)fgets((char*)ptr, size, stream);
}


/**
 * @brief wfc_sys_setbuf関数
 *
 * @param[in]     *stream    ファイルポインタ
 * @param[in]     *ptr       バッファ領域
 *
 * @retval    戻り値無し
 *
 */
extern WFC_VOID wfc_sys_setbuf(WFC_FILE *stream, WFC_UINT8 *ptr) {
    setbuf(stream, (char*)ptr);
}


/**
 * @brief wfc_sys_strcpy関数
 *
 * @param[in,out]    *s1    複写先配列
 * @param[in]        *s2    複写元文字列
 *
 * @retval    複写後の文字列
 *
 */
extern WFC_UINT8* wfc_sys_strcpy(WFC_UINT8 *s1, const WFC_UINT8 *s2) {
    return (WFC_UINT8*)strcpy((char*)s1, (const char*)s2);
}


/**
 * @brief wfc_sys_strncpy関数
 *
 * @param[in,out]    *s1    複写先配列
 * @param[in]        *s2    複写元文字列
 * @param[in]        n      複写文字配列長(型)
 *
 * @retval    複写後の文字列
 *
 */
extern WFC_UINT8* wfc_sys_strncpy(WFC_UINT8 *s1, const WFC_UINT8 *s2, WFC_UINT16 n) {
    return (WFC_UINT8*)strncpy((char*)s1, (const char*)s2, n);
}


/**
 * @brief wfc_sys_strcat関数
 *
 * @param[in,out]    *s1    連結先配列
 * @param[in]        *s2    連結元文字列
 *
 * @retval    連結後の文字列
 *
 */
extern WFC_UINT8* wfc_sys_strcat(WFC_UINT8 *s1, const WFC_UINT8 *s2) {
    return (WFC_UINT8*)strcat((char*)s1, (const char*)s2);
}


/**
 * @brief wfc_sys_strlen関数
 *
 * @param[in]    *s    文字列
 *
 * @retval    文字列長
 *
 */
extern WFC_INT32 wfc_sys_strlen(const WFC_UINT8 *s) {
    return (WFC_INT32)strlen((const char*)s);
}


/**
 * @brief wfc_sys_strcmp関数
 *
 * @param[in]    *s1    比較文字列１
 * @param[in]    *s2    比較文字列２
 *
 * @retval    =0    等値
 * @retval    <0    *s1 < *s2
 * @retval    >0    *s1 > *s2
 *
 */
extern WFC_INT32 wfc_sys_strcmp(const WFC_UINT8 *s1, const WFC_UINT8 *s2) {
    return strcmp((const char*)s1, (const char*)s2);
}


/**
 * @brief wfc_sys_strstr関数
 *
 * @param[in]    *s1    文字列
 * @param[in]    *s2    部分文字列
 *
 * @retval    部分文字列の開始位置のポインタ
 *
 */
extern WFC_UINT8* wfc_sys_strstr(WFC_UINT8 *s1, WFC_UINT8 *s2) {
    return (WFC_UINT8*)strstr((char*)s1, (char*)s2);
}


/**
 * @brief wfc_sys_strtokr関数
 *
 * @param[in]     *str         分解対象文字列
 * @param[in]     *delim       区切り文字群
 * @param[out]    **saveptr    分解対象文字列
 *
 * @retval    !=NULL    字句(トークン)へのポインタ
 * @retval    NULL      トークンがない場合 or エラー
 *
 */
extern WFC_UINT8* wfc_sys_strtokr(WFC_UINT8 *str, const WFC_UINT8 *delim, WFC_UINT8 **saveptr) {
    WFC_UINT8 *head;    /* 文字列先頭 */
    WFC_UINT8 *tail;    /* 文字列終端 */

    /* 初回実行時、分解対象文字列を保持 */
    if (str != NULL) {
        *saveptr = str;
    }

    /* 次のトークン先頭 */
    head = *saveptr;
    if (head == NULL) {
        return NULL;
    }

    /* 区切り文字検索 */
    while ((*head != 0) && (strchr((const char *)delim, *head))) {
        head++;
    }

    /* 分解対象文字列の終端 */
    if (*head == 0) {
        *saveptr = NULL;
        return NULL;
    }

    /* トークン終端を検索 */
    tail = head;
    while ((*tail != 0) && !(strchr((const char *)delim, *tail))) {
        tail++;
    }

    /* トークンの終端を保持 */
    if (*tail == 0) {
        *saveptr = NULL;
    } else {
        *tail = 0;
        tail++;
        *saveptr = tail;
    }

    return head;
}


/**
 * @brief wfc_sys_strtok関数
 *
 * @param[in]    *str      分解対象文字列
 * @param[in]    *delim    区切り文字群
 * @param[in]    *delim    区切り文字群
 *
 * @retval    !=NULL    字句(トークン)へのポインタ
 * @retval    NULL      トークンがない場合 or エラー
 *
 */
extern WFC_UINT8* wfc_sys_strtok(WFC_UINT8 *str, const WFC_UINT8 *delim) {
    return (WFC_UINT8*)strtok((char*)str, (const char*)delim);
}


/**
 * @brief wfc_sys_strtol関数
 *
 * @param[in]     *s          変換対象文字列
 * @param[out]    **endptr    区切り文字群
 * @param[in]     base        基数
 *
 * @retval    >0    sの値
 * @retval    =0    失敗
 *
 */
extern WFC_INT32 wfc_sys_strtol(WFC_UINT8 *s, WFC_UINT8 **endptr, WFC_INT32 base) {
    WFC_INT32 ret;

    errno = 0;
    ret = strtol((char*)s, (char**)endptr, (int)base);
    if (errno == ERANGE) {
        return 0; /*NCH*/
    }
    return ret;
}


/**
 * @brief wfc_sys_atoi関数
 *
 * @param[in]    *nptr    整数型変換対象文字列
 *
 * @retval    変換された値
 *
 */
extern WFC_INT16 wfc_sys_atoi(WFC_UINT8 *nptr) {
    WFC_INT32 ret;

    ret = wfc_sys_strtol(nptr, NULL, 10);
    return (WFC_INT16)ret;
}


/**
 * @brief wfc_sys_sprintf関数
 *
 * @param[out]    *dst    出力バッファ
 * @param[in]     *fmt    出力形式
 * @param[in]     ...     仮引数
 *
 * @retval    vsprintfの戻り値
 *
 */
extern WFC_INT32 wfc_sys_sprintf(WFC_UINT8 *dst, const WFC_UINT8 *fmt, ...) {
    va_list args;
    WFC_INT32 ret;

    va_start(args, fmt);
    ret = vsprintf((char*)dst, (const char*)fmt, args);
    va_end(args);

    return ret;
}


/**
 * @brief wfc_sys_nj_strcpy関数
 *
 *   NJ_CHAR文字列をコピーする
 *   標準関数strcpy()のNJ_CHAR版(NULL含む)
 *
 * @param[out]    *dst    コピー先文字列
 * @param[in]     *src    コピー元文字列
 *
 * @retval    dstのアドレス
 *
 * @note
 *  - NJ_CHAR_NULを含む文字列コピーを行う。
 *
 * @attention
 *  - コピー先文字列は終端がNJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_UINT16* wfc_sys_nj_strcpy(WFC_UINT16 *dst, WFC_UINT16 *src) {
    WFC_UINT16 *ret = dst;

    while (*src != NJ_CHAR_NUL) {
        *dst++ = *src++;
    }
    *dst = *src;
    return ret;
}


/**
 * @brief wfc_sys_nj_strncpy関数
 *
 *   NJ_CHAR文字列をコピーする（コピー文字列長指定）
 *   標準関数strncpy()のNJ_CHAR版(NUL含む)
 *
 * @param[out]    *dst    コピー先文字列
 * @param[in]     *src    コピー元文字列
 * @param[in]     n       コピー文字配列長(NJ_CHAR型)
 *
 * @retval    dstのアドレス
 *
 * @note
 *  - コピー元文字列がlenよりも短ければ、dstの残り部分をNJ_CHAR_NULで埋める。
 *
 * @attention
 *  - コピー元文字列がlenよりも長い場合、dstはNJ_CHAR_NULで終了しない。
 *
 */
extern WFC_UINT16* wfc_sys_nj_strncpy(WFC_UINT16 *dst, WFC_UINT16 *src, WFC_UINT16 n) {
    WFC_UINT16 *d = dst;

    while (n != 0) {
        if (*src == NJ_CHAR_NUL) {
            while (n != 0) {
                *d++ = NJ_CHAR_NUL;
                n--;
            }
            break;
        } else {
            *d++ = *src++;
        }
        n--;
    }
    return dst;
}


/**
 * @brief wfc_sys_nj_strlen関数
 *
 *   NJ_CHAR文字列の長さをカウントする
 *   標準関数strlen()のNJ_CHAR版
 *
 * @param[in]    *c    入力文字列
 *
 * @retval    文字配列長(NJ_CHAR型)
 *
 * @attention
 *  - 入力文字列は、NJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_UINT16 wfc_sys_nj_strlen(WFC_UINT16 *c) {

    WFC_UINT16 count = 0;

    while (*c++ != NJ_CHAR_NUL) {
        count++;
    }
    return count;
}


/**
 * @brief wfc_sys_nj_strcmp関数
 *
 *   NJ_CHAR文字列を比較する
 *   標準関数strcmp()のNJ_CHAR版
 *
 * @param[in]    *s1    比較文字列A
 * @param[in]    *s2    比較文字列B
 *
 * @retval    >0     s1 > s2
 * @retval    =0     s1 = s2
 * @retval    <0     s1 < s2
 *
 * @attention
 *  - 比較文字列Aは、NJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_INT16 wfc_sys_nj_strcmp(WFC_UINT16 *s1, WFC_UINT16 *s2) {

    while (1) {
        if (*s1 != *s2++) {
            return WFC_CHAR_DIFF(s1, (s2 - 1));
        }
        if (*s1++ == NJ_CHAR_NUL) {
            break;
        }
    }
    return (0);
}


/**
 * @brief wfc_sys_nj_strncmp関数
 *
 *   NJ_CHAR文字列を比較する
 *   標準関数strncmp()のNJ_CHAR版
 *
 * @param[in]    *s1    比較文字列A
 * @param[in]    *s2    比較文字列B
 * @param[in]    n      比較文字配列数(NJ_CHAR型)
 *
 * @retval    >0     s1 > s2
 * @retval    =0     s1 = s2
 * @retval    <0     s1 < s2
 *
 * @attention
 *  - 比較文字列Aは、NJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_INT16 wfc_sys_nj_strncmp(WFC_UINT16 *s1, WFC_UINT16 *s2, WFC_UINT16 n) {

    while (n != 0) {
        if (*s1 != *s2++) {
            return WFC_CHAR_DIFF(s1, (s2 - 1));
        }
        if (*s1++ == NJ_CHAR_NUL) {
            break;
        }
        n--;
    }
    return (0);
}


/**
 * @brief wfc_sys_nj_strcat関数
 *
 *   NJ_CHAR文字列を連結する
 *   標準関数strcat()のNJ_CHAR版
 *
 * @param[out]    *dst    連結先文字列
 * @param[in]     *src    連結元文字列
 *
 * @retval    連結後文字列
 *
 * @attention
 *  - 連結先文字列・連結元文字列共に、NJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_CHAR* wfc_sys_nj_strcat(WFC_CHAR *dst, WFC_CHAR *src) {
    WFC_UINT16 *d = dst;
    WFC_UINT16 len;

    len = wfc_sys_nj_strlen(dst);

    d += len;
    while (*src != NJ_CHAR_NUL) {
        *d++ = *src++;
    }
    *d = NJ_CHAR_NUL;
    return dst;
}


/**
 * @brief wfc_sys_mkdirs
 *
 * @param[in]    *path    作成するパス
 *
 * @retval  0  成功
 * @retval -1  エラー
 */
extern WFC_INT16 wfc_sys_mkdirs(WFC_UINT8 *path) {
    WFC_UINT8 parent_path[WFC_FILE_PATH_LEN + WFC_TERM_LEN];
    WFC_UINT8 *pos;

    if (path == NULL) {
        return (-1);
    }

    if (wfc_sys_strlen(path) > WFC_FILE_PATH_LEN) {
        return (-1);
    }

    wfc_sys_strcpy(parent_path, path);

    pos = (WFC_UINT8*)strrchr((const char*)parent_path, '/');
    if (pos == NULL) {
        return (-1);
    }

    *pos = '\0';

    errno = 0;
#ifdef WIN32
    if (_mkdir((const char*)parent_path) < 0) {
#else /* WIN32 */
    if (mkdir((const char*)parent_path, S_IRWXU) < 0) {
#endif /* WIN32 */
        if (errno == EEXIST) {
            return 0;
        } else if (errno == ENOENT) {
            if (wfc_sys_mkdirs(parent_path) < 0) {
                return (-1); /*NCH*/
            }

            errno = 0;
#ifdef WIN32
            if (_mkdir((const char*)parent_path) < 0) {
#else /* WIN32 */
            if (mkdir((const char*)parent_path, S_IRWXU) < 0) {
#endif /* WIN32 */
                if (errno == EEXIST) {
                    return 0;
                }
                return (-1); /*NCH*/
            }
        } else {
            return (-1); /*NCH*/
        }
    }
    return 0;
}


/**
 * @brief wfc_sys_nj_charlen
 *
 *   WFC_CHAR文字列の文字数をカウントする
 *
 * @param[in]    c     入力文字列
 *
 * @retval    文字配列長(NJ_CHAR型)
 *
 * @attention
 *  - 入力文字列は、NJ_CHAR_NUL文字で終了していること。
 *
 */
extern WFC_UINT16 wfc_sys_nj_charlen(WFC_CHAR *c) {
    WFC_UINT16 count = 0;

    while (*c != WFC_CHAR_NUL) {
        count++;
        c += WFC_CHAR_LEN(c);
    }
    return count;
}

/**
 * wfc_sys_get_allocator_malloc_func 関数ポインタ取得
 *
 * @param[in]  ptr : 対象のポインタ
 *
 * @retval >=0 関数ポインタ
 */
WFC_ALLOCATOR_MALLOC_IF wfc_sys_get_allocator_malloc_func(void *ptr) {
    return (WFC_ALLOCATOR_MALLOC_IF)ptr;
}

/**
 * wfc_sys_get_allocator_malloc_func 関数ポインタ取得
 *
 * @param[in]  ptr : 対象のポインタ
 *
 * @retval >=0 関数ポインタ
 */
WFC_ALLOCATOR_FREE_IF wfc_sys_get_allocator_free_func(void *ptr) {
    return (WFC_ALLOCATOR_FREE_IF)ptr;
}
