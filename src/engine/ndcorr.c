/**
 * @file
 *   入力補正データアダプタ
 *
 *   入力補正データへのアクセス関数を提供する
 *
 * @author
 *   Copyright(C) OMRON DIGITAL Co., Ltd. 2015-2025 All Rights Reserved.
 *
 *   Includes SimString
 *
 *    Copyright (c) 2009,2010 Naoaki Okazaki
 *    All rights reserved.
 *
 *    Redistribution and use in source and binary forms, with or without
 *    modification, are permitted provided that the following conditions are met:
 *        * Redistributions of source code must retain the above copyright
 *          notice, this list of conditions and the following disclaimer.
 *        * Redistributions in binary form must reproduce the above copyright
 *          notice, this list of conditions and the following disclaimer in the
 *          documentation and/or other materials provided with the distribution.
 *        * Neither the names of the authors nor the names of its contributors
 *          may be used to endorse or promote products derived from this
 *          software without specific prior written permission.
 *
 *    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 *    "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 *    LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
 *    A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER
 *    OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 *    EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 *    PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
 *    PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
 *    LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING
 *    NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 *    SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 *
 */

/************************************************/
/*           インクルードファイル               */
/************************************************/
#include "nj_lib.h"
#include "nj_err.h"
#include "nj_dicif.h"
#include "nj_ext.h"
#include "nj_dic.h"
#include "njd.h"


/************************************************/
/*        static 変数宣言                       */
/************************************************/

/************************************************/
/*              define  宣  言                  */
/************************************************/
#define MAX_CORRECT_YOMI_LEN(h)  ((NJ_UINT32) (NJ_INT32_READ((h) + 0x10)))
#define IS_CONVERT_INTERNAL_CODE(h)  ((NJ_UINT16) (NJ_INT16_READ((h) + 0x14)))
#define CONVERT_CODE_NUM(h)  ((NJ_UINT16) (NJ_INT16_READ((h) + 0x16)))
#define CONVERT_CODE_TOP_ADDR(h)  ((NJ_UINT8*) ((h) + NJ_INT32_READ((h) + 0x18)))
#define CONVERT_CODE(h, i)  ((NJ_CHAR*) ((h) + ((i) * sizeof(NJ_CHAR))))
#define INPUT_ERROR_WORD_NUM(h)  ((NJ_UINT32) (NJ_INT32_READ((h) + 0x1C)))
#define INPUT_ERROR_TOP_ADDR(h)  ((NJ_UINT8*) ((h) + NJ_INT32_READ((h) + 0x20)))
#define INPUT_ERROR_WORD_DATA_ADDR(h)  ((NJ_UINT8*) ((h) + NJ_INT32_READ(h)))
#define INPUT_ERROR_YOMI(h, w, i)  ((NJ_UINT8*) ((h) + NJ_INT32_READ((w) + ((i) * 8))))
#define INPUT_ERROR_WORD_INFO(w, i)  ((NJ_UINT32) (NJ_INT32_READ((w) + ((i) * 8) + 4)))
#define CORRECT_YOMI_WORD_NUM(h)  ((NJ_UINT32) (NJ_INT32_READ((h) + 0x24)))
#define CORRECT_YOMI_TOP_ADDR(h)  ((NJ_UINT8*) ((h) + NJ_INT32_READ((h) + 0x28)))
#define CORRECT_YOMI_SUB_TOP_ADDR(h, i)  (NJ_INT32_READ((h) + 0x2C + ((i) * 4)) ? \
                ((NJ_UINT8*) ((h) + NJ_INT32_READ((h) + 0x2C + ((i) * 4)))) : NULL)

#define GET_WORD_ID_FROM_WORD_INFO(v)  ((NJ_UINT32) ((v) & 0x000FFFFF))
#define GET_WORD_NUM_FROM_WORD_INFO(v)  ((NJ_UINT16) (((v) >> 20) & 0x00000FFF))

/**
 * 3つの値から最小の値を取得
 *
 * @param[in]      a : 値1
 * @param[in]      b : 値2
 * @param[in]      c : 値3
 *
 * @return             最小値
 */
#define MIN_COST(a, b, c) ((a) > (b) ? ((b) > (c) ? (c) : (b)) : ((a) > (c) ? (c) : (a)))

/** 検索位置  設定情報 */
#define CURRENT_INFO_SET (NJ_UINT8) 0x10
/** 候補無し時のloct.currentの値 */
#define LOC_CURRENT_NO_ENTRY  0xffffffffU

/** 内部コード 先頭文字コード */
#define INTERNAL_CODE_HEAD 0x80
/** 分割時両端文字 */
#define SPLIT_END_CHAR 0x01

/* 最大補正閾値 */
#define MAX_THRESHOLD 100
/* 補正操作最大コスト */
#define MAX_CORRECT_COST 10

/* 連文節変換時の1文節あたりの最大補正差分 */
#define MULTIPLE_DIFF_LIMIT 5

/* ソート処理時に必要なスタックサイズ */
#define SORT_STACK_SIZE 10

/************************************************/
/*              prototype  宣  言               */
/************************************************/
static NJ_VOID convert_internal_code(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset);
static NJ_VOID get_gram(NJ_UINT8* str, NJ_UINT16 str_len, NJ_UINT8 index, NJ_UINT8 is_convert, NJ_UINT8* ngram);
static NJ_INT16 search_input_error_word(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset);
static NJ_INT16 search_correct_yomi(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset);
static NJ_INT16 open_hash_table(NJ_CORRECT_CLASS *corr, NJ_SEARCH_LOCATION_SET *loctset, NJ_UINT8 sub_idx);
static NJ_INT16 hash_search(NJ_CORRECT_CLASS *corr, NJ_UINT8 *str, NJ_UINT8 is_convert, NJ_MATCH_VALUE *match_list);
static NJ_UINT32 hash_function(NJ_VOID* key, NJ_UINT8 size);
static NJ_VOID sort_match_list(NJ_MATCH_VALUE* list, NJ_INT8 left, NJ_INT8 right);
static NJ_INT16 binary_search(NJ_UINT8* first, NJ_UINT8* last, NJ_UINT32 target);
static NJ_INT16 sort_correct_diff(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset, NJ_SEARCH_CACHE *psrhCache);
static NJ_INT8 get_correct_diff(NJ_CLASS *iwnn, NJ_CHAR *str1, NJ_UINT16 str1_len, NJ_CHAR *str2, NJ_UINT16 str2_len, NJ_CORRECT_OPTION *option);
static NJ_INT16 get_char_index(NJ_CORRECT_REPLACE_COSTSET* costset, NJ_CHAR target);
static NJ_VOID sort_cache_storebuff(NJ_CACHE_INFO* buff, NJ_INT16 left, NJ_INT16 right);
static NJ_INT16 corr_search_data(NJ_SEARCH_CONDITION *condition, NJ_SEARCH_LOCATION_SET *loctset, NJ_UINT16 dic_idx);
static NJ_INT16 corr_search_data_fore(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *condition, NJ_SEARCH_LOCATION_SET *loctset, NJ_UINT16 dic_idx);


/**
 * 入力文字列を内部コードに変換し、2-gramに分割する
 *
 * @param[in/out] iwnn      : 解析情報クラス
 * @param[in]     con       : 検索条件
 * @param[in]     loctset   : 検索位置
 */
static NJ_VOID convert_internal_code(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset) {
    NJ_UINT8* correct_data;
    NJ_UINT8* convert_code_top;
    NJ_CHAR* src = con->yomi;
    NJ_UINT8* dst = iwnn->correct_area.converted_str;
    NJ_INT16 ret;
    NJ_UINT16 convert_code_num;
    NJ_INT16 mid, low, high;
    NJ_UINT8 i;
    NJ_UINT8 is_convert;
    NJ_UINT8 match_flag;
    NJ_UINT8 gram_len;


    correct_data = (NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT];

    /* 内部コード変換有無取得 */
    is_convert = (NJ_UINT8) IS_CONVERT_INTERNAL_CODE(correct_data);

    if (is_convert) {
        /* 変換コード登録数取得 */
        convert_code_num = CONVERT_CODE_NUM(correct_data);

        /* 変換ルール先頭アドレス取得 */
        convert_code_top = CONVERT_CODE_TOP_ADDR(correct_data);

        /* 変換ルールから読み文字を検索 */
        for (i = 0; i < con->ylen; i++) {
            match_flag = 0;

            low = 1;
            high = convert_code_num;
            while (low <= high) {
                mid = (low + high) / 2;

                ret = nj_strncmp(&src[i], CONVERT_CODE(convert_code_top, mid), 1);
                if (ret == 0) {
                    dst[i] = INTERNAL_CODE_HEAD + mid;
                    match_flag = 1;
                    break;
                } else if (ret < 0) {
                    high = mid - 1;
                } else {
                    low = mid + 1;
                }
            }

            /* 変換ルールに存在しない場合、INTERNAL_CODE_HEADに変換 */
            if (match_flag == 0) {
                dst[i] = INTERNAL_CODE_HEAD;
            }
        }
        dst[i] = 0;
    } else {
        nj_memcpy(dst, (NJ_UINT8*) src, con->ylen * sizeof(NJ_CHAR));
        dst[con->ylen * sizeof(NJ_CHAR)]       = 0x00;
        dst[(con->ylen * sizeof(NJ_CHAR)) + 1] = 0x00;
    }

    /* 文字列分割 */
    gram_len = con->ylen + NJ_GRAM_LEN - 1;
    for (i = 0; i < gram_len; i++) {
        get_gram(dst, con->ylen, i, is_convert, iwnn->correct_area.split_str[i]);
    }
}


/**
 * 指定インデックスの分割文字列(2-gram)を取得する
 *
 * @param[in]     str        : 分割前文字列
 * @param[in]     str_len    : 分割前文字数
 * @param[in]     index      : 指定インデックス
 * @param[in]     is_convert : 内部コード変換有無
 * @param[out]    ngram      : 分割文字列
 */
static NJ_VOID get_gram(NJ_UINT8* str, NJ_UINT16 str_len, NJ_UINT8 index, NJ_UINT8 is_convert, NJ_UINT8* ngram) {
    NJ_UINT8 i;
    NJ_INT8 str_index;


    if (is_convert) {
        /* 内部コード変換あり時は1byteで処理 */
        for (i = 0; i < NJ_GRAM_LEN; i++) {
            str_index = i + index - (NJ_GRAM_LEN - 1);
            if ((str_index < 0) || (str_index >= str_len)) {
                ngram[i] = SPLIT_END_CHAR;
            } else {
                ngram[i] = str[str_index];
            }
        }
    } else {
        /* 内部コード変換なし時は2byteで処理 */
        for (i = 0; i < NJ_GRAM_LEN; i++) {
            str_index = (i + index - (NJ_GRAM_LEN - 1)) * sizeof(NJ_CHAR);
            if ((str_index < 0) || (str_index >= (NJ_INT8) (str_len * sizeof(NJ_CHAR)))) {
                ngram[i * sizeof(NJ_CHAR)] = 0;
                ngram[(i * sizeof(NJ_CHAR)) + 1] = SPLIT_END_CHAR;
            } else {
                nj_memcpy((ngram + (i * NJ_GRAM_LEN)), (str + str_index), sizeof(NJ_CHAR));
            }
        }
    }
}


/**
 * 誤入力DBから補正単語を検索する *
 *
 * @param[in/out] iwnn      : 解析情報クラス
 * @param[in]     con       : 検索条件
 * @param[in]     loctset   : 検索位置
 *
 * @retval     0    検索候補なし
 * @retval     1    検索候補あり
 */
static NJ_INT16 search_input_error_word(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset) {
    NJ_UINT8*        correct_data;
    NJ_UINT8*        input_error_top;
    NJ_UINT8*        word_data_top;
    NJ_CORRECT_INFO* correct_info = &(iwnn->correct_area.correct_info);
    NJ_UINT32        word_num;
    NJ_UINT32        mid, low, high;
    NJ_INT16         ret;
    NJ_UINT16        is_convert;
    NJ_UINT8         is_find = 0;

    correct_data = (NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT];

    /* 誤入力DBに登録されている単語数を取得 */
    word_num = INPUT_ERROR_WORD_NUM(correct_data);
    if (word_num == 0) {
        /* 単語数0の場合、候補なしを返す */
        return 0;
    }

    /* 内部コード変換有無取得 */
    is_convert = IS_CONVERT_INTERNAL_CODE(correct_data);

    /* 誤入力DBの先頭アドレスを取得 */
    input_error_top = INPUT_ERROR_TOP_ADDR(correct_data);

    /* 単語データ先頭アドレス */
    word_data_top = INPUT_ERROR_WORD_DATA_ADDR(input_error_top);

    /* 誤入力DBから一致する文字列を検索 */
    low = 0;
    high = word_num;
    while (low < high) {
        mid = (low + high) / 2;

        /* 終端文字も含めてメモリー比較 */
        if (is_convert) {
            ret = nj_memcmp(iwnn->correct_area.converted_str,
                            INPUT_ERROR_YOMI(input_error_top, word_data_top, mid),
                            con->ylen + 1);
        } else {
            ret = nj_memcmp(iwnn->correct_area.converted_str,
                            INPUT_ERROR_YOMI(input_error_top, word_data_top, mid),
                            (con->ylen + 1) * sizeof(NJ_CHAR));
        }

        if (ret == 0) {
            is_find = 1;
        }

        if (ret > 0) {
            low = mid + 1;
        } else {
            high = mid;
        }
    }

    if (is_find == 1) {
        ret = 0;
    } else {
        return 0;
    }

    /* 検索文字列の重複がある場合の処理 */
    while ((ret == 0) && (correct_info->correct_count < NJ_SEARCH_CACHE_SIZE)) {
        /* 一致する単語が見つかった場合、情報を保存する */
        correct_info->correct_value[correct_info->correct_count] = INPUT_ERROR_WORD_INFO(word_data_top, low);
        correct_info->correct_type[correct_info->correct_count] = NJ_CORRECT_TYPE_DB;
        correct_info->correct_count++;

        low++;
        if (low >= word_num) {
            break;
        }

        /* 終端文字も含めてメモリー比較 */
        if (is_convert) {
            ret = nj_memcmp(iwnn->correct_area.converted_str,
                            INPUT_ERROR_YOMI(input_error_top, word_data_top, low),
                            con->ylen + 1);
        } else {
            ret = nj_memcmp(iwnn->correct_area.converted_str,
                            INPUT_ERROR_YOMI(input_error_top, word_data_top, low),
                            (con->ylen + 1) * sizeof(NJ_CHAR));
        }
    }

    return 1;
}


/**
 * 類似読みデータから補正単語を検索する
 *
 * @param[in/out] iwnn      : 解析情報クラス
 * @param[in]     con       : 検索条件
 * @param[in]     loctset   : 検索位置
 *
 * @retval    <0    エラー
 * @retval     0    検索候補なし
 * @retval     1    検索候補あり
 */
static NJ_INT16 search_correct_yomi(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con, NJ_SEARCH_LOCATION_SET *loctset) {
    NJ_CORRECT_CLASS* corr;
    NJ_MATCH_VALUE*   match_list;
    NJ_CORRECT_WORK*  cand;
    NJ_CORRECT_WORK*  cand_buff;
    NJ_UINT8*         handle;
    NJ_UINT8*         data_top;
    NJ_UINT8*         current_addr;
    NJ_UINT8*         first;
    NJ_UINT8*         last;
    NJ_UINT32         i, j;
    NJ_UINT32         current_value;
    NJ_UINT32         max_yomi_len;
    NJ_UINT16         candidate_num;
    NJ_UINT16         list_cnt, cand_cnt;
    NJ_INT16          ret;
    NJ_INT16          match_flag = 0;
    NJ_UINT8          is_convert;
    NJ_UINT8          qsize;
    NJ_UINT8          xsize, xmin, xmax;
    NJ_UINT8          mmin, min_queries;
    NJ_UINT8          threshold;
    NJ_UINT8          work_rev_flag;


    /* 類似読みデータの単語登録数が0の場合、候補なしを返す */
    if (!CORRECT_YOMI_WORD_NUM((NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT])) {
        return 0;
    }

    /* 補正対象辞書内の最大読み文字列バイト長を取得 */
    max_yomi_len = MAX_CORRECT_YOMI_LEN((NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT]);

    handle = (NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT];
    corr = &(iwnn->correct_area);
    match_list = corr->work.correct_yomi_work.match_list;

    /* 内部コード変換有無取得 */
    is_convert = (NJ_UINT8) IS_CONVERT_INTERNAL_CODE(handle);

    /* 類似読み単語データの先頭アドレス取得 */
    data_top = CORRECT_YOMI_TOP_ADDR(handle);

    /* 入力文字列の分割数を取得 */
    qsize = con->ylen + NJ_GRAM_LEN - 1;

    /* 検索方法のより、検索する文字数を切り替える */
    if (con->operation == NJ_CUR_OP_COMP) {
        /* 正引き完全一致の場合、同一文字数のみ */
        xmin = xmax = qsize;
    } else {
        /* 正引き前方一致の場合、±1文字 */
        xmin = qsize - 1;
        xmax = qsize + 1;
    }

    /* 補正強度から閾値を計算 */
    if (iwnn->environment.correct_option != NULL) {
        threshold = MAX_THRESHOLD - iwnn->environment.correct_option->strength;
    } else {
        threshold = MAX_THRESHOLD - NJ_DEFAULT_CORRECT_STRENGTH; /*NCH*/
    }

    /* 文字数ごとに検索 */
    for (xsize = xmin; xsize <= xmax; xsize++) {
        if ((xsize < NJ_GRAM_LEN) || (((xsize - (NJ_GRAM_LEN - 1)) * sizeof(NJ_CHAR)) > max_yomi_len)) {
            continue;
        }

        /* 該当文字数のサブデータからハッシュテーブルを取得 */
        ret = open_hash_table(corr, loctset, xsize - NJ_GRAM_LEN);
        if (ret <= 0) {
            continue;
        }
        /* 分割文字列の一致が1つ以上ある単語を検索 */
        for (i = 0; i < qsize; i++) {
            hash_search(corr, corr->split_str[i], is_convert, &match_list[i]);
        }

        /* 分割文字列が一致する単語数の昇順に1次解析結果をソートする */
        sort_match_list(match_list, 0, qsize - 1);

        /* 最小マッチ数を算出する(切り上げ)  */
        mmin = ((threshold * (qsize + xsize)) + ((MAX_THRESHOLD + threshold) - 1)) / (MAX_THRESHOLD + threshold);
        if (mmin == 0) {
            /* 1マッチ以上は必ず必要 */
            mmin++;
        }

        candidate_num = 0;

        work_rev_flag = 0;
        cand      = corr->work.correct_yomi_work.correct_work1;
        cand_buff = corr->work.correct_yomi_work.correct_work2;

        min_queries = qsize - mmin + 1;
        for (i = 0; i < min_queries; i++) {
            list_cnt = 0;
            cand_cnt = 0;
            current_addr = match_list[i].value_addr;
            last = match_list[i].value_addr + (match_list[i].value_num * sizeof(NJ_UINT32));

            while ((cand_cnt < candidate_num) || (current_addr != last)) {
                current_value = NJ_INT32_READ(current_addr);
                if ((cand_cnt >= candidate_num) || ((current_addr!= last) && (cand->offset > current_value))) {
                    if (mmin == 1) {
                        corr->correct_info.correct_value[corr->correct_info.correct_count] = NJ_INT32_READ(data_top + current_value);
                        corr->correct_info.correct_type[corr->correct_info.correct_count] = NJ_CORRECT_TYPE_YOMI;
                        corr->correct_info.correct_count++;
                        match_flag = 1;
                        list_cnt--;
                        if (corr->correct_info.correct_count >= NJ_SEARCH_CACHE_SIZE) {
                            /* キャッシュ溢れ */
                            return ret;
                        }
                    } else {
                        cand_buff[list_cnt].offset = current_value;
                        cand_buff[list_cnt].match_num = 1;
                    }
                    current_addr += sizeof(NJ_UINT32);
                } else if ((current_addr == last) || ((cand_cnt < candidate_num) && (cand->offset < current_value))) {
                    cand_buff[list_cnt].offset = cand->offset;
                    cand_buff[list_cnt].match_num = cand->match_num;
                    cand++;
                    cand_cnt++;
                } else {
                    cand->match_num++;
                    if (cand->match_num >= mmin) {
                        corr->correct_info.correct_value[corr->correct_info.correct_count] = NJ_INT32_READ(data_top + cand->offset);
                        corr->correct_info.correct_type[corr->correct_info.correct_count] = NJ_CORRECT_TYPE_YOMI;
                        corr->correct_info.correct_count++;
                        match_flag = 1;
                        list_cnt--;
                        if (corr->correct_info.correct_count >= NJ_SEARCH_CACHE_SIZE) {
                            /* キャッシュ溢れ */
                            return ret;
                        }
                    } else {
                        cand_buff[list_cnt].offset = cand->offset;
                        cand_buff[list_cnt].match_num = cand->match_num;
                    }
                    cand++;
                    cand_cnt++;
                    current_addr += sizeof(NJ_UINT32);
                }
                list_cnt++;
                if (list_cnt >= NJ_CORRECT_WORK_SIZE) {
                    /* ワーク領域溢れ */
                    break;
                }
            }

            /* ワーク領域の切り替え */
            if (work_rev_flag) {
                cand      = corr->work.correct_yomi_work.correct_work1;
                cand_buff = corr->work.correct_yomi_work.correct_work2;
                work_rev_flag = 0;
            } else {
                cand      = corr->work.correct_yomi_work.correct_work2;
                cand_buff = corr->work.correct_yomi_work.correct_work1;
                work_rev_flag = 1;
            }
            candidate_num = list_cnt;
        }

        /* ステップ1で候補なし */
        if (candidate_num == 0) {
            continue;
        }


        for (; i < qsize; i++) {
            list_cnt = 0;
            first = match_list[i].value_addr;
            last = match_list[i].value_addr + ((match_list[i].value_num - 1) * sizeof(NJ_UINT32));

            for (j = 0; j < candidate_num; j++) {
                if (binary_search(first, last, cand->offset)) {
                    cand->match_num++;
                }

                if (cand->match_num >= mmin) {
                    corr->correct_info.correct_value[corr->correct_info.correct_count] = NJ_INT32_READ(data_top + cand->offset);
                    corr->correct_info.correct_type[corr->correct_info.correct_count] = NJ_CORRECT_TYPE_YOMI;
                    corr->correct_info.correct_count++;
                    match_flag = 1;
                    if (corr->correct_info.correct_count >= NJ_SEARCH_CACHE_SIZE) {
                        /* キャッシュ溢れ */
                        return ret;
                    }
                } else if (cand->match_num + (qsize - i - 1) >= mmin) {
                    cand_buff[list_cnt].offset = cand->offset;
                    cand_buff[list_cnt].match_num = cand->match_num;
                    list_cnt++;
                }

                cand++;
            }

            /* ワーク領域の切り替え */
            if (work_rev_flag) {
                cand      = corr->work.correct_yomi_work.correct_work1;
                cand_buff = corr->work.correct_yomi_work.correct_work2;
                work_rev_flag = 0;
            } else {
                cand      = corr->work.correct_yomi_work.correct_work2;
                cand_buff = corr->work.correct_yomi_work.correct_work1;
                work_rev_flag = 1;
            }
            candidate_num = list_cnt;

            if (candidate_num == 0) {
                break;
            }
        }
    }

    return match_flag;
}


/**
 * 補正データから指定サブデータ内のハッシュテーブルを取り出す
 *
 * @param[in/out]  corr     入力補正作業領域
 * @param[in]      loctset  検索位置
 * @param[in]      sub_idx  指定サブデータのインデックス
 *
 * @retval    0    サブDBなし
 * @retval    1    取得成功
 */
static NJ_INT16 open_hash_table(NJ_CORRECT_CLASS *corr, NJ_SEARCH_LOCATION_SET *loctset, NJ_UINT8 sub_idx) {
    NJ_HASH_TABLE_INFO* hash_info;
    NJ_UINT8*           p_sub_data;
    NJ_UINT32           size;
    NJ_UINT32           offset;
    NJ_UINT16           num;
    NJ_UINT16           i;


    /* サブデータの先頭アドレス取得 */
    corr->sub_data_handle = CORRECT_YOMI_SUB_TOP_ADDR((NJ_UINT8*) loctset->loct.ext_area[NJ_TYPE_EXT_AREA_CORRECT], sub_idx);
    if (corr->sub_data_handle == NULL) {
        return 0;
    }
    p_sub_data = corr->sub_data_handle;

    /* サイズチェック */
    size = NJ_INT32_READ(p_sub_data);
    if (size <= 0) {
        return 0;
    }
    p_sub_data += sizeof(NJ_UINT32);

    hash_info = corr->work.correct_yomi_work.hash_table_info;

    /* ハッシュテーブル取得 */
    for (i = 0; i < NJ_HASH_SIZE; i++) {
        offset = NJ_INT32_READ(p_sub_data);
        p_sub_data += sizeof(NJ_UINT32);
        num = (NJ_UINT16) NJ_INT32_READ(p_sub_data);
        p_sub_data += sizeof(NJ_UINT32);

        if (offset) {
            hash_info[i].hash_tables = (NJ_UINT32*) (corr->sub_data_handle + offset);
            hash_info[i].table_num = num;
        } else {
            hash_info[i].hash_tables = NULL;
            hash_info[i].table_num = 0;
        }
    }

    return 1;
}


/**
 * ハッシュ探索でサブデータから分割文字列にマッチする単語を検索
 *
 * @param[in]     corr          入力補正作業領域
 * @param[in]     str           分割文字列
 * @param[in]     is_convert    内部コード変換有無
 * @param[out]    match_list    入力補正作業領域
 *
 * @retval    0    検索候補なし
 * @retval    1    検索候補あり
 */
static NJ_INT16 hash_search(NJ_CORRECT_CLASS *corr, NJ_UINT8 *str, NJ_UINT8 is_convert, NJ_MATCH_VALUE *match_list) {
    NJ_HASH_TABLE_INFO* hash_info;
    NJ_UINT8*           current_table;
    NJ_UINT8*           data;
    NJ_UINT32           hash_value;
    NJ_UINT32           k;
    NJ_UINT8            str_size;


    /* 文字列サイズ取得 */
    if (is_convert) {
        str_size = NJ_GRAM_LEN;
    } else {
        str_size = NJ_GRAM_LEN * sizeof(NJ_CHAR);
    }

    /* 分割文字列からハッシュ値を取得し、 */
    hash_value = hash_function(str, str_size);
    hash_info = &(corr->work.correct_yomi_work.hash_table_info[hash_value % NJ_HASH_SIZE]);

    if (hash_info->table_num && hash_info->hash_tables != NULL) {
        k = (hash_value >> 8) % hash_info->table_num;
        current_table = NULL;

        while (current_table = (NJ_UINT8*) &hash_info->hash_tables[k * 2], NJ_INT32_READ(current_table + sizeof(NJ_UINT32))) {
            if (NJ_INT32_READ(current_table) == hash_value) {
                data = corr->sub_data_handle + NJ_INT32_READ(current_table + sizeof(NJ_UINT32));
                if (nj_memcmp(str, data, str_size) == 0) {
                    data += str_size;
                    match_list->value_num = (NJ_UINT16) (NJ_INT32_READ(data) / sizeof(NJ_UINT32));
                    match_list->value_addr = data + sizeof(NJ_UINT32);
                    return 1;
                }
            }
            k = (k + 1) % hash_info->table_num;
        }
    }

    /* 候補なし */
    match_list->value_num = 0;
    match_list->value_addr = NULL;
    return 0;
}


/**
 * 文字列からハッシュ値を算出する
 *
 * @param[in]    key    ハッシュキーとなる文字列
 * @param[in]    size   キーのバイトサイズ
 *
 * @retval    ハッシュ値
 */
static NJ_UINT32 hash_function(NJ_VOID* key, NJ_UINT8 size) {
    NJ_UINT32 m = 0x5bd1e995;
    NJ_INT32  r = 24;
    NJ_UINT32 seed = 0x87654321;
    NJ_UINT32 h = seed ^ size;
    NJ_INT8*  data = (NJ_INT8*) key;
    NJ_UINT32 k;


    while (size >= 4) {
        k = NJ_INT32_READ(data);

        k *= m; 
        k ^= k >> r; 
        k *= m; 
        
        h *= m; 
        h ^= k;

        data += 4;
        size -= 4;
    }

    if (size == 3) {
        h ^= (NJ_UINT32)data[2] << 16; /*NCH*/
    }
    if (size == 3 || size == 2) {
        h ^= (NJ_UINT32)data[1] << 8;
    }
    if (size == 3 || size == 2 || size == 1) {
        h ^= data[0];
        h *= m;
    }

    h ^= h >> 13;
    h *= m;
    h ^= h >> 15;

    return h;
}


/**
 * 類似読みデータからの1次解析結果を、検索数昇順にソートする
 *
 * @param[in/out]    list     1次解析結果
 * @param[in]        left     ソート範囲の左端インデックス
 * @param[in]        right    ソート範囲の右端インデックス
 */
static NJ_VOID sort_match_list(NJ_MATCH_VALUE* list, NJ_INT8 left, NJ_INT8 right) {
    NJ_MATCH_VALUE tmp_value;
    NJ_UINT16      check_num;
    NJ_INT8        lstack[SORT_STACK_SIZE];
    NJ_INT8        rstack[SORT_STACK_SIZE];
    NJ_INT8        l, r, tmp_val;
    NJ_INT8        stack_ptr = 0;

    lstack[stack_ptr] = left;
    rstack[stack_ptr] = right;
    stack_ptr++;

    while (stack_ptr-- > 0) {
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        check_num = list[(l + r) / 2].value_num;

        while (l <= r) {
            while (list[l].value_num < check_num) {
                l++;
            }

            while (list[r].value_num > check_num) {
                r--;
            }

            if (l > r) {
                break;
            }

            if (list[l].value_num != list[r].value_num) {
                tmp_value = list[l];
                list[l]   = list[r];
                list[r]   = tmp_value;
            }
            l++;
            r--;
        }

        if ((r - left) < (right - l)) {
            tmp_val = left;
            left = l;
            l = tmp_val;
            tmp_val = right;
            right = r;
            r = tmp_val;
        }

        if (left < r) {
            lstack[stack_ptr] = left;
            rstack[stack_ptr] = r;
            stack_ptr++;
        }

        if (l < right) {
            lstack[stack_ptr] = l;
            rstack[stack_ptr] = right;
            stack_ptr++;
        }
    }
}


/**
 * 指定の範囲内で値を二分探索する
 *
 * @param[in]    first    指定範囲始まり
 * @param[in]    last     指定範囲終わり
 * @param[in]    target   検索する値
 *
 * @retval    0    ヒットなし
 * @retval    1    ヒットあり
 */
static NJ_INT16 binary_search(NJ_UINT8* first, NJ_UINT8* last, NJ_UINT32 target) {
    NJ_UINT8* low = first;
    NJ_UINT8* high = last;
    NJ_UINT8* middle;
    NJ_UINT32 middle_val;


    while (low <= high) {
        middle = low + (high - low) / 2;
        if (((middle - low) % sizeof(NJ_UINT32)) != 0) {
            middle -= 2;
        }
        middle_val = NJ_INT32_READ(middle);
        if (target == middle_val) {
            return 1;
        } else if (target < middle_val) {
            high = middle - sizeof(NJ_UINT32);
        } else {
            low = middle + sizeof(NJ_UINT32);
        }
    }

    return 0;
}


/**
 * 類似読み候補の補正差分を取得し、ソートする
 *
 * @param[in]     iwnn      : 解析情報クラス
 * @param[in]     con       : 検索条件
 * @param[in]     loctset   : 検索位置
 * @param[out]    psrhCache : キャッシュ管理領域
 *
 * @retval    <0     エラー
 * @retval    >=0    キャッシュ領域に保存した補正データ数
 */
static NJ_INT16 sort_correct_diff(NJ_CLASS *iwnn, NJ_SEARCH_CONDITION *con,
                                  NJ_SEARCH_LOCATION_SET *loctset, NJ_SEARCH_CACHE *psrhCache) {
    NJ_CORRECT_CLASS* corr;
    NJ_WORD           word;
    NJ_CHAR           stroke[NJ_MAX_LEN + NJ_TERM_LEN];
    NJ_UINT32         word_id;
    NJ_UINT32         result_data;
    NJ_INT16          stroke_len;
    NJ_UINT16         i;
    NJ_UINT16         cnt = 0;
    NJ_UINT16         data_num;
    NJ_INT8           diff;


    corr = &(iwnn->correct_area);

    for (i = 0; i < corr->correct_info.correct_count; i++) {
        /* 結果取得 */
        result_data = corr->correct_info.correct_value[i];

        /* 先頭単語ID取得 */
        word_id = GET_WORD_ID_FROM_WORD_INFO(result_data);

        /* 単語データ数取得 */
        data_num = GET_WORD_NUM_FROM_WORD_INFO(result_data);

        /* 読み文字列を取得 */
        word.stem.loc = loctset->loct;
        word.stem.loc.current = word_id;
        word.stem.loc.status = con->operation;
        word.stem.info1 = con->ylen;
        if (loctset->loct.type == NJ_DIC_H_TYPE_ON_STORAGE) {
            stroke_len = njd_s_get_stroke(&word, stroke, sizeof(stroke));
        } else {
            stroke_len = njd_t_get_stroke(&word, stroke, sizeof(stroke));
        }
        if (stroke_len < 0) {
            return stroke_len; /*NCH*/
        }

        /* 補正差分の設定 */
        switch (corr->correct_info.correct_type[i]) {
        case NJ_CORRECT_TYPE_YOMI:    /* 類似読み補正候補 */
            /* 補正差分を取得 */
            diff = get_correct_diff(iwnn, con->yomi, con->ylen, stroke, stroke_len,
                                    iwnn->environment.correct_option);
            if ((diff < 0) ||
                ((iwnn->environment.type == NJ_ANALYZE_CONVERSION_MULTIPLE_CORRECT) && (diff > MULTIPLE_DIFF_LIMIT))) {
                /* 使用しない */
                continue;
            }
            break;

        case NJ_CORRECT_TYPE_DB:      /* 誤入力DB候補 */
            /* 正引き完全一致検索で、入力と取得した読みの文字数が異なる場合 */
            if ((con->operation == NJ_CUR_OP_COMP) &&
                (stroke_len != con->ylen)) {
                /* 使用しない */
                continue;
            }

            diff = NJ_DIFF_CORRECT_DB;
            break;

        case NJ_CORRECT_TYPE_NONE:    /* 補正なし */
        default:
            diff = 0;
            break;
        }

        /* キャッシュ領域に保存 */
        psrhCache->storebuff[cnt].current = word_id;
        psrhCache->storebuff[cnt].top = word_id;
        psrhCache->storebuff[cnt].bottom = word_id + data_num - 1;
        psrhCache->storebuff[cnt].diff = diff;
        cnt++;
    }

    if (cnt != 0) {
        /* キャッシュ管理領域を補正差分でソート */
        sort_cache_storebuff(psrhCache->storebuff, 0, cnt - 1);
    }

    return cnt;
}


/**
 * 補正差分を求める
 *
 * @param[in]    iwnn              解析情報クラス
 * @param[in]    str1              入力文字列
 * @param[in]    str1_len          入力文字列長
 * @param[in]    str2              辞書内読み文字列
 * @param[in]    str2_len          辞書内読み文字列長
 * @param[in]    option            補正オプション
 *
 * @retval     <0    補正差分制限オーバー
 * @retval    >=0    補正差分
 */
static NJ_INT8 get_correct_diff(NJ_CLASS *iwnn,
                                NJ_CHAR *str1, NJ_UINT16 str1_len,
                                NJ_CHAR *str2, NJ_UINT16 str2_len,
                                NJ_CORRECT_OPTION *option) {
    NJ_CORRECT_REPLACE_COSTSET* replace_cost;
    NJ_UINT16 (*d)[NJ_MAX_LEN + 1];
    NJ_INT16  index1, index2;
    NJ_INT16  ret;
    NJ_UINT8  i, j;
    NJ_UINT8  cost;


    d = iwnn->correct_area.work.diff_work;
    replace_cost = option->replace_costset;

    /* 初期化 */
    for (i = 0; i < str1_len; i++) {
        d[i][0] = i * MAX_CORRECT_COST;
    }
    for (i = 0; i < str2_len; i++) {
        d[0][i] = i * MAX_CORRECT_COST;
    }

    /* 距離計算 */
    for (i = 1; i <= str1_len; i++) {
        /* str1の文字検索 */
        if (replace_cost != NULL) {
            index1 = get_char_index(replace_cost, str1[i - 1]);
        } else {
            /* 置換コストが設定されていない場合 */
            index1 = -1;
        }

        for (j = 1; j <= str2_len; j++) {
            if (str1[i - 1] == str2[j - 1]) {
                /* 一致する場合、差分0 */
                cost = 0;
            } else if (index1 < 0) {
                /* 置換コストテーブルに存在しない場合、差分10 */
                cost = MAX_CORRECT_COST;
            } else {
                /* str2の文字検索 */
                index2 = get_char_index(replace_cost, str2[j - 1]);
                if (index2 < 0) {
                    /* 置換コストテーブルに存在しない場合、差分10 */
                    cost = MAX_CORRECT_COST;
                } else {
                    cost = replace_cost->cost_table[(index1 * replace_cost->char_count) + index2];
                }
            }

            d[i][j] = MIN_COST(d[i - 1][j] + MAX_CORRECT_COST,
                               d[i][j - 1] + MAX_CORRECT_COST,
                               d[i - 1][j - 1] + cost);

            /* 転置のチェック */
            if ((i > 1) && (j > 1) &&
                (str1[i - 1] == str2[j - 2]) && (str1[i - 2] == str2[j - 1])) {
                if (d[i][j] > (d[i - 2][j - 2] + option->transpose_cost)) {
                    d[i][j] = d[i - 2][j - 2] + option->transpose_cost;
                }
            }
        }
    }

    ret = d[str1_len][str2_len];
    if (str1_len < str2_len) {
        /* 挿入 */
        ret -= (MAX_CORRECT_COST - option->insert_cost);
    } else if (str1_len > str2_len) {
        /* 削除 */
        if ((nj_strncmp(str1, str2, str2_len) == 0) ||
            (nj_strncmp((str1 + 1), str2, str2_len) == 0)) {
            /* 先頭または末尾の削除は不採用とする */
            return (-1);
        }
        ret -= (MAX_CORRECT_COST - option->delete_cost);
    }

    /* 最大値制限のチェック */
    if (ret > option->diff_limit) {
        return (-1);
    }

    return (NJ_INT8) ret;
}


/**
 * 置換コストセットの登録文字リストから指定の文字を検索する
 *
 * @param[in]    costset    置換コストセット
 * @param[in]    target     検索する文字
 *
 * @retval     -1    検索結果なし
 * @retval    >=0    登録文字リスト内での検索対象文字インデックス
 */
static NJ_INT16 get_char_index(NJ_CORRECT_REPLACE_COSTSET* costset, NJ_CHAR target) {
    NJ_INT16 mid, low, high;


    low = 0;
    high = costset->char_count;
    while (low <= high) {
        mid = (low + high) / 2;

        if (mid >= costset->char_count) {
            return (-1);
        }

        if (target == costset->char_list[mid]) {
            return mid;
        } else if (target < costset->char_list[mid]) {
            high = mid - 1;
        } else {
            low = mid + 1;
        }
    }

    /* 検索結果なし */
    return (-1);
}


/**
 * キャッシュ情報を、補正差分0→-1→整数昇順にソートする
 *
 * @param[in/out]    buff     キャッシュ情報
 * @param[in]        left     ソート範囲の左端インデックス
 * @param[in]        right    ソート範囲の右端インデックス
 */
static NJ_VOID sort_cache_storebuff(NJ_CACHE_INFO* buff, NJ_INT16 left, NJ_INT16 right) {
    NJ_CACHE_INFO tmp_buff;
    NJ_INT16      lstack[SORT_STACK_SIZE];
    NJ_INT16      rstack[SORT_STACK_SIZE];
    NJ_UINT16     i;
    NJ_UINT16     cnt = 0;
    NJ_INT16      l, r, tmp_val;
    NJ_INT8       check_diff;
    NJ_INT8       stack_ptr = 0;

    /* 補正差分0は先頭に移動する */
    for (i = left; i < right; i++) {
        if (buff[i].diff == 0) {
            tmp_buff = buff[i];
            buff[i] = buff[left + cnt];
            buff[left + cnt] = tmp_buff;
            cnt++;
        }
    }

    lstack[stack_ptr] = left + cnt;
    rstack[stack_ptr] = right;
    stack_ptr++;

    while (stack_ptr-- > 0) {
        /* 補正差分0を除いて昇順にソートする */
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        check_diff = buff[(l + r) / 2].diff;

        while (l <= r) {
            while (buff[l].diff < check_diff) {
                l++;
            }

            while (buff[r].diff > check_diff) {
                r--;
            }

            if (l > r) {
                break;
            }

            if (buff[l].diff != buff[r].diff) {
                tmp_buff = buff[l];
                buff[l]  = buff[r];
                buff[r]  = tmp_buff;
            }
            l++;
            r--;
        }

        if ((r - left) < (right - l)) {
            tmp_val = left;
            left = l;
            l = tmp_val;
            tmp_val = right;
            right = r;
            r = tmp_val;
        }

        if (left < r) {
            lstack[stack_ptr] = left;
            rstack[stack_ptr] = r;
            stack_ptr++;
        }

        if (l < right) {
            lstack[stack_ptr] = l;
            rstack[stack_ptr] = right;
            stack_ptr++;
        }
    }
}


/**
 * 正引き完全一致(補正)検索の時の次候補を検索する（次候補の情報は検索位置(loctset)に設定する）
 *
 * @param[in]     condition : 検索条件
 * @param[in,out]   loctset : 検索位置
 *
 * @retval                0   検索候補なし
 * @retval                1   検索候補あり
 */
static NJ_INT16 corr_search_data(NJ_SEARCH_CONDITION *condition,
                                 NJ_SEARCH_LOCATION_SET *loctset,
                                 NJ_UINT16 dic_idx) {
    NJ_SEARCH_CACHE *psrhCache;
    NJ_UINT32 cursor;
    NJ_UINT16 index;
    NJ_UINT16 f_hinsi, b_hinsi;
    NJ_UINT16 i;
    NJ_INT16  hindo;


    psrhCache = condition->ds->dic[dic_idx].srhCache;
    index = loctset->loct.current_cache;

    /* 初回検索でない場合、次に進める */
    if (GET_LOCATION_STATUS(loctset->loct.status) != NJ_ST_SEARCH_NO_INIT) {
        if (psrhCache->storebuff[index].current < psrhCache->storebuff[index].bottom) {
            psrhCache->storebuff[index].current++;
        } else {
            index++;
        }
    }

    for (i = index; i < NJ_SEARCH_CACHE_SIZE; i++) {
        if (psrhCache->storebuff[i].current == LOC_CURRENT_NO_ENTRY) {
            break;
        }

        /* top ～ bottom の範囲で最大頻度の候補を探す。*/
        for (cursor = psrhCache->storebuff[i].current; cursor <= psrhCache->storebuff[i].bottom; cursor++) {
            /* 変換頻度を取得する */
            if (loctset->loct.type == NJ_DIC_H_TYPE_ON_STORAGE) {
                hindo = njd_s_get_henkan_hindo(cursor, condition, loctset, &f_hinsi, &b_hinsi);
            } else {
                hindo = njd_t_get_henkan_hindo(cursor, condition, loctset, &f_hinsi, &b_hinsi);
            }

            if (hindo >= 0) {
                /* 前品詞が検索条件と一致するかチェック */
                if (njd_connect_test(condition, f_hinsi, b_hinsi)) {
                    loctset->loct.status        = NJ_ST_SEARCH_READY;
                    loctset->loct.current       = cursor;
                    loctset->loct.top           = psrhCache->storebuff[i].top;
                    loctset->loct.bottom        = psrhCache->storebuff[i].bottom;
                    loctset->loct.current_info  = CURRENT_INFO_SET;
                    loctset->loct.current_cache = i;
                    loctset->loct.diff          = psrhCache->storebuff[i].diff;
                    loctset->cache_freq = CALCULATE_HINDO(hindo, loctset->dic_freq.base,
                                                          loctset->dic_freq.high, FUSION_DIC_FREQ_DIV);
                    loctset->cache_freq = NORMALIZE_HINDO(loctset->cache_freq, loctset->dic_freq_max, loctset->dic_freq_min);
                    psrhCache->storebuff[i].current = cursor;

                    /* 検索候補あり */
                    return 1;
                }
            }
        }
    }

    /* 次候補無し */
    loctset->loct.status = NJ_ST_SEARCH_END;
    return 0;
}


/**
 * 正引き前方一致検索－あいまい検索時、次候補を取得する
 *
 * @param[in]          iwnn : 解析情報クラス
 * @param[in]     condition : 検索条件
 * @param[in,out]   loctset : 検索位置
 * @param[in]       dic_idx : 辞書のインデックス
 *
 * @retval    0   検索候補なし
 * @retval    1   検索候補あり
 */
static NJ_INT16 corr_search_data_fore(NJ_CLASS *iwnn,
                                      NJ_SEARCH_CONDITION *condition,
                                      NJ_SEARCH_LOCATION_SET *loctset,
                                      NJ_UINT16 dic_idx) {
    NJ_SEARCH_CACHE *psrhCache;
    NJ_INT32  hindo = INIT_HINDO;
    NJ_INT32  hindo_max = INIT_HINDO;
    NJ_UINT32 cursor;
    NJ_INT32  hindo_cur = 0;
    NJ_UINT32 word_id_cur = 0;
    NJ_UINT16 hindo_index = 0;
    NJ_UINT16 index;
    NJ_UINT16 i;
    NJ_INT8   diff_cur = 0;
    NJ_INT8   diff_min = INIT_DIFF;
    NJ_UINT8  relation_chk_flg = 0;


    psrhCache = condition->ds->dic[dic_idx].srhCache;
    index = loctset->loct.current_cache;

    if (GET_LOCATION_STATUS(loctset->loct.status) != NJ_ST_SEARCH_NO_INIT) {
        word_id_cur = loctset->loct.current;

        /* 現在単語位置の予測頻度を取得する */
        if (loctset->loct.type == NJ_DIC_H_TYPE_ON_STORAGE) {
            hindo_cur = njd_s_get_yosoku_hindo(iwnn, word_id_cur, loctset, &relation_chk_flg, dic_idx);
        } else {
            hindo_cur = njd_t_get_yosoku_hindo(iwnn, word_id_cur, loctset, &relation_chk_flg, dic_idx);
        }
        /* 現在単語位置の補正差分を取得する */
        diff_cur = psrhCache->storebuff[index].diff;
    }

    for (i = 0; i < NJ_SEARCH_CACHE_SIZE; i++) {
        if (psrhCache->storebuff[i].current == LOC_CURRENT_NO_ENTRY) {
            break;
        }

        if (((diff_cur < 0) && (psrhCache->storebuff[i].diff == 0)) ||
            ((diff_cur > 0) && (psrhCache->storebuff[i].diff < diff_cur))) {
            continue;
        }

        if ((hindo_max != INIT_HINDO) &&
            (((diff_min == 0) && (psrhCache->storebuff[i].diff != diff_min)) ||
             ((diff_min != 0) && (psrhCache->storebuff[i].diff > diff_min)))) {
            break;
        }

        /* top ～ bottom の範囲で最大頻度の候補を探す。*/
        for (cursor = psrhCache->storebuff[i].top; cursor <= psrhCache->storebuff[i].bottom; cursor++) {
            /* 予測頻度を取得する */
            if (loctset->loct.type == NJ_DIC_H_TYPE_ON_STORAGE) {
                hindo = njd_s_get_yosoku_hindo(iwnn, cursor, loctset, &relation_chk_flg, dic_idx);
            } else {
                hindo = njd_t_get_yosoku_hindo(iwnn, cursor, loctset, &relation_chk_flg, dic_idx);
            }
            if (hindo < 0) {
                /* 予測未使用 */
                continue;
            }

            if ((GET_LOCATION_STATUS(loctset->loct.status) != NJ_ST_SEARCH_NO_INIT) &&
                (psrhCache->storebuff[i].diff == diff_cur)) {
                /*
                 * 次の場合、ループを進める
                 * ・選択中の単語より頻度が大きい
                 */
                if (hindo > hindo_cur) {
                    continue;
                }

                /*
                 * 選択中の単語と頻度が同じで次の場合、ループを進める
                 * ・選択中の単語よりキャッシュインデックスが小さい
                 * ・選択中の単語よりキャッシュインデックスが同じで、単語IDが小さい
                 */
                if (hindo == hindo_cur) {
                    if ((i < index) ||
                        ((index == i) && (cursor <= word_id_cur))) {
                        continue;
                    }
                }
            }

            /* 最高頻度値の単語番号、頻度値を取得 */
            if (hindo > hindo_max) {
                hindo_max = hindo;
                psrhCache->storebuff[i].current = cursor;
                diff_min = (NJ_UINT8) psrhCache->storebuff[i].diff;
                hindo_index = i;
                /* 取得した候補が絞込検索候補であった場合 */
                if (relation_chk_flg == 1) {
                    /* 絞込検索候補フラグの立てる */
                    iwnn->wk_relation_cand_flg[dic_idx] = 1; /*NCH*/
                } else {
                    /* 絞込検索候補フラグの落とす */
                    iwnn->wk_relation_cand_flg[dic_idx] = 0;
                }
            }
        }
    }

    /* 見つかった単語情報を返す */
    if (hindo_max != INIT_HINDO) {
        loctset->loct.status        = NJ_ST_SEARCH_READY;
        loctset->loct.current       = psrhCache->storebuff[hindo_index].current;
        loctset->loct.top           = psrhCache->storebuff[hindo_index].top;
        loctset->loct.bottom        = psrhCache->storebuff[hindo_index].bottom;
        loctset->loct.current_info  = CURRENT_INFO_SET;
        loctset->loct.current_cache = hindo_index;
        loctset->loct.diff          = psrhCache->storebuff[hindo_index].diff;
        loctset->cache_freq = CALCULATE_HINDO(hindo_max, loctset->dic_freq.base,
                                              loctset->dic_freq.high, FUSION_DIC_FREQ_DIV);
        loctset->cache_freq = NORMALIZE_HINDO(loctset->cache_freq, loctset->dic_freq_max, loctset->dic_freq_min);
        return 1;
    }

    /* 検索終了の属性を設定 */
    loctset->loct.status = NJ_ST_SEARCH_END;
    return 0;
}


/************************************************/
/* Global関数                                   */
/************************************************/
/**
 * 入力補正データチェック処理
 *
 * @param[in]  dic_type      辞書ハンドルタイプ
 * @param[in]  handle        辞書ハンドル
 * @param[in]  correct_data  入力補正データ
 * @param[in]  size          入力補正データサイズ
 *
 * @retval     1    正常終了
 * @retval    <0    エラー
 */
NJ_INT16 njd_corr_check_correct_data(NJ_UINT8 dic_type, NJ_DIC_HANDLE handle, NJ_VOID *correct_data, NJ_UINT32 size) {
    NJ_UINT8 *correct_tmp;
    NJ_UINT8 *handle_tmp;
    NJ_UINT8 *check_data_addr;
    NJ_UINT32 data_size;
    NJ_UINT32 check_data_offset;
    NJ_UINT32 check_data_size;
    NJ_UINT32 max_yomi_len;
    NJ_UINT16 i;


    /* 入力補正データチェック */
    correct_tmp = (NJ_UINT8*) correct_data;

    /* 識別子 */
    if (NJ_INT32_READ(correct_tmp) != NJ_DIC_CORRECT_DATA_IDENTIFIER) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CORR_CHECK_CORRECT_DATA, NJ_ERR_FORMAT_INVALID);
    }
    correct_tmp += sizeof(NJ_UINT32);

    /* データサイズ */
    data_size = NJ_INT32_READ(correct_tmp);
    correct_tmp += sizeof(NJ_UINT32);
    if (size != data_size) {
        /* サイズエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CORR_CHECK_CORRECT_DATA, NJ_ERR_PARAM_EXT_AREA_INVALID_SIZE);
    }

    /* チェックデータ先頭アドレス取得 */
    check_data_offset = NJ_INT32_READ(correct_tmp);
    check_data_addr = (NJ_UINT8*) correct_data;
    check_data_addr += check_data_offset;
    correct_tmp += sizeof(NJ_UINT32);

    /* チェックデータサイズ取得 */
    check_data_size = NJ_INT32_READ(correct_tmp);
    correct_tmp += sizeof(NJ_UINT32);

    /* 辞書と入力補正データの共通データ比較 */
    if (dic_type == NJ_DIC_H_TYPE_ON_STORAGE) {
        handle_tmp = GET_STORAGE_CACHE_HEAD(handle);
    } else {
        handle_tmp = handle;
    }
    for (i = 0; i < check_data_size; i++) {
        if (*check_data_addr++ != *handle_tmp++) {
            return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CORR_CHECK_CORRECT_DATA, NJ_ERR_FORMAT_INVALID);
        }
    }

    /* 最大読み長 */
    max_yomi_len = NJ_INT32_READ(correct_tmp);
    if (max_yomi_len > (NJ_MAX_LEN * sizeof(NJ_CHAR))) {
        /* サイズエラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CORR_CHECK_CORRECT_DATA, NJ_ERR_PARAM_EXT_AREA_INVALID_SIZE);
    }

    /* 終端識別子 */
    if (NJ_INT32_READ((NJ_UINT8*) correct_data + data_size - NJ_DIC_CORRECT_ID_LEN) != NJ_DIC_CORRECT_DATA_IDENTIFIER) {
        return NJ_SET_ERR_VAL(NJ_FUNC_NJD_CORR_CHECK_CORRECT_DATA, NJ_ERR_FORMAT_INVALID);
    }

    return 1;
}


/**
 * 入力補正辞書アダプタ 類似語検索
 *
 * @param[in/out]  iwnn    : 解析情報クラス
 * @param[in]      con     : 検索条件
 * @param[in/out]  loctset : 検索位置
 * @param[in]      dic_idx : 辞書インデックス番号
 *
 * @retval    <0    エラー
 * @retval     0    検索候補なし
 * @retval     1    検索候補あり
 */
NJ_INT16 njd_corr_search_word(NJ_CLASS *iwnn,
                              NJ_SEARCH_CONDITION *con,
                              NJ_SEARCH_LOCATION_SET *loctset,
                              NJ_UINT16 dic_idx) {
    NJ_SEARCH_CACHE *psrhCache;
    NJ_CORRECT_INFO *correct_info;
    NJ_INT16 ret = 0;
    NJ_UINT16 i;


    psrhCache = con->ds->dic[dic_idx].srhCache;
    correct_info = &(iwnn->correct_area.correct_info);

    /* 初回検索時 */
    if (GET_LOCATION_STATUS(loctset->loct.status) == NJ_ST_SEARCH_NO_INIT) {
        /* 初期化 */
        for (i = correct_info->correct_count; i < NJ_SEARCH_CACHE_SIZE; i++) {
            psrhCache->storebuff[i].current = LOC_CURRENT_NO_ENTRY;
        }

        /* 内部コードに変換(内部で2-gramに分割) */
        convert_internal_code(iwnn, con, loctset);

        /* 誤入力DBから単語データ検索 */
        ret = search_input_error_word(iwnn, con, loctset);
        if (ret < 0) {
            return ret; /*NCH*/
        }

        if (correct_info->correct_count < NJ_SEARCH_CACHE_SIZE) {
            /* 類似読み検索 */
            ret = search_correct_yomi(iwnn, con, loctset);
            if (ret < 0) {
                return ret; /*NCH*/
            }
            if (correct_info->correct_count == 0) {
                /* 該当候補データなし */
                loctset->loct.status = NJ_ST_SEARCH_END;
                return 0;
            }
        }

        /* 取得した補正候補を補正差分の昇順にソートする */
        ret = sort_correct_diff(iwnn, con, loctset, psrhCache);
        if (ret <= 0) {
            loctset->loct.status = NJ_ST_SEARCH_END;
            return ret;
        }

    }

    switch (con->operation) {
    case NJ_CUR_OP_COMP:
        ret = corr_search_data(con, loctset, dic_idx);
        break;

    case NJ_CUR_OP_FORE:
        ret = corr_search_data_fore(iwnn, con, loctset, dic_idx);
        break;

    default:
        /* 該当候補データなし */
        loctset->loct.status = NJ_ST_SEARCH_END; /*NCH*/
        break; /*NCH*/
    }

    return ret;
}
