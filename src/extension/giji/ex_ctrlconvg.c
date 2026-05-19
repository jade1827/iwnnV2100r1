/**
 * @file
 *  [拡張]不自然な変換抑制擬似辞書
 *
 * @author
 * (C) OMRON DIGITAL Co., Ltd. 2026 All Rights Reserved.
 */
#include "ex_ctrlconvg.h"
#include "nj_ext.h"
#include "njd.h"
#include "nj_dic.h"

/*****************************
 * 内部用 定義値 *
 *****************************/

#define COEF_LEN         5  /**< 係数の数       */
#define VALUE_ARRAY_NUM  4  /**< 数値格納数     */
#define VALUE_LIMIT  10000  /**< 桁上がりの数値 */

/*****************************
 * 内部用 構造体宣言 *
 *****************************/

 /** 不自然な連文節変換計算用の構造体 */
typedef struct {
    NJ_INT32 value[VALUE_ARRAY_NUM]; /**< インデックス0: 0.1以上の位, インデックス1～:0.1未満の位 */
    NJ_UINT8 sign;                   /**< 0: 正の数, 1:負の数   */
} JUDGEMENT_VALUE;

static const JUDGEMENT_VALUE coefficient[COEF_LEN] = {
    {{0,  5566,  3540,  6404}, 0}, /**<  係数[0] :  0.0556635406404 */
    {{7,   866,  4562,  4279}, 1}, /**<  係数[1] : -0.7086645624279 */
    {{0,  5670,  1154,  8540}, 1}, /**<  係数[2] : -0.0567011548540 */
    {{1,  4579,  8917,  1826}, 1}, /**<  係数[3] : -0.1457989171826 */
    {{0,  9389,  6983,  2993}, 1}, /**<  係数[4] : -0.0938969832993 */
};

/**< 切片    : 2.79772627999987 - 閾値 1.5 */
static const JUDGEMENT_VALUE intercept = {{12, 9772, 6279, 9998}, 0};

/*****************************
 * 内部関数 プロトタイプ宣言 *
 *****************************/
static NJ_INT16 njg_ctrlconv_search_word(NJ_CLASS *iwnn, NJ_CTRLCONV_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle);
static NJ_INT16 njg_ctrlconv_get_word_info(NJ_CLASS *iwnn, NJ_CTRLCONV_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message);
static NJ_INT16 njg_ctrlconv_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_CTRLCONV_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size);

/* 不自然な連文節変換関連 */
static void calc_judgement_value(JUDGEMENT_VALUE *strange, const JUDGEMENT_VALUE *add, NJ_INT32 multi);
static NJ_INT8 judge_strange_conversion(NJC_SENTENCE *sentence);


/**
 * 不自然な変換抑制擬似辞書 辞書インタフェース
 *
 * @param[in,out] iwnn      iWnn内部情報(通常は参照のみ)
 * @param[in]     request   iWnnからの処理要求
 *                          - NJG_OP_SEARCH：初回検索
 *                          - NJG_OP_SEARCH_NEXT：次候補検索
 *                          - NJG_OP_GET_WORD_INFO：単語情報取得
 *                          - NJG_OP_GET_STROKE：読み文字列取得
 *                          - NJG_OP_GET_STRING：表記文字列取得
 * @param[in,out] message   iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval >=0 [NJG_OP_SEARCHの場合]
 *                1:候補あり、0:候補なし
 *             [NJG_OP_SEARCH_NEXTの場合]
 *                1:候補あり、0:候補なし
 *             [NJG_OP_GET_WORD_INFOの場合]
 *                0:正常終了
 *             [NJG_OP_GET_STROKEの場合]
 *                読み文字列長
 *             [NJG_OP_GET_STRINGの場合]
 *                表記文字列長
 *             [NJG_OP_GET_ADDITIONALの場合]
 *                付加情報文字列長
 *             [NJG_OP_LEARNの場合]
 *                0:正常終了、<0:エラー
 *             [NJG_OP_UNDO_LEARNの場合]
 *                0:正常終了、<0:エラー
 * @retval <0  エラー
 */
NJ_EXTERN NJ_INT16 njex_ctrlconv_giji_dic(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_CTRLCONV_WORK *work;
    NJ_DIC_HANDLE handle = NULL;
    NJ_INT16  ret = 0;    /* 関数戻り値 */

    if ((iwnn == NULL) ||
        (message == NULL)) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /*NCH*/
    }

    if (message->dic_idx >= NJ_MAX_DIC) {
        /* エンジン内部からの呼び出しのため、
           本箇所を通ることはない */
        return 0; /*NCH*/
    }

    /* 不自然な変換抑制用ワーク領域がない場合は、動作しない。 */
    if (iwnn->option_data.ctrlconv_work == NULL) {
        if (request == NJG_OP_SEARCH) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
        }
        if ((request == NJG_OP_SEARCH_NEXT)     ||
            (request == NJG_OP_GET_WORD_INFO)   ||
            (request == NJG_OP_GET_STROKE)      ||
            (request == NJG_OP_GET_STRING)      ||
            (request == NJG_OP_GET_ADDITIONAL)) {
            /* NJG_OP_SEARCHを完了せずにこのリクエストが来てはいけない */
            return (-1);
        }
        return 0;
    } else {
        /* 作業領域を情報記憶領域として扱う */
        work = (NJ_CTRLCONV_WORK *)iwnn->option_data.ctrlconv_work;
    }

    /* 連文節変換結果がバッファリングされていない場合は、（連文節変換結果が存在しない場合）候補なし */
    if (work->phrNum == 0) {
        return 0;
    }

    /* 非対応操作処理 */
    switch (request) {
    case NJG_OP_SEARCH:
    case NJG_OP_SEARCH_NEXT:
    case NJG_OP_GET_WORD_INFO:
    case NJG_OP_GET_STROKE:
    case NJG_OP_GET_STRING:
        break;

    case NJG_OP_GET_ADDITIONAL:
    case NJG_OP_LEARN:
    case NJG_OP_UNDO_LEARN:
    case NJG_OP_ADD_WORD:
    case NJG_OP_DEL_WORD:
        /* 非対応の操作 */
        return 0;
    default:
        return (-1);
    }


    /* 処理要求に応じた処理を実行 */
    switch (request) {
    case NJG_OP_SEARCH:
        /*
        * 内部状態チェック
        * 下記の条件を全て満たす場合のみ検索を行う
        * ・予測オプションに「不自然な変換抑制有効」
        * ・予測変換時詳細状態が「不自然な変換抑制擬似候補」
        */
        if (((iwnn->environment.option.mode & NJ_CONTROL_CONV_ON) == 0)                 ||
            (iwnn->environment.type != NJ_ANALYZE_CTRLCONV)) {

            message->location->loct.status = NJ_ST_SEARCH_END_EXT;
            return 0;
        }

        /* 検索処理を行う */
        ret = njg_ctrlconv_search_word(iwnn, work, message, handle);
        if (ret <= 0) {
            /* 候補作成不可 */
            message->location->loct.status = NJ_ST_SEARCH_END;
            return ret;
        }

        message->location->loct.current      = 0;
        message->location->loct.current_info = 0x10;
        message->location->loct.status       = NJ_ST_SEARCH_READY;
        ret = 1;
        break;

    case NJG_OP_SEARCH_NEXT:
        /* 次候補検索 */
        message->location->loct.status = NJ_ST_SEARCH_END;
        ret = 0;
        break;

    case NJG_OP_GET_WORD_INFO:
        ret = njg_ctrlconv_get_word_info(iwnn, work, message);
        if (ret <= 0) {
            message->location->loct.status = NJ_ST_SEARCH_END_EXT;  /*NCH*/
            return ret;                                             /*NCH*/
        }
        ret = 0;
        break;

    case NJG_OP_GET_STROKE:
        ret = njg_ctrlconv_get_string(iwnn, request, work, message->word, message->stroke, message->stroke_size);
        break;

    case NJG_OP_GET_STRING:
        ret = njg_ctrlconv_get_string(iwnn, request, work, message->word, message->string, message->string_size);
        break;
    }

    return ret;
}


/**
 * 不自然な変換抑制候補の作成
 *
 * @param[in]        iwnn       iWnn内部情報(通常は参照のみ)
 * @param[in,out]    work       作業領域
 * @param[in]        message    iWnn←→擬似辞書間でやり取りする情報
 * @param[in]        handle     検索辞書ハンドル
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 * @retval <0  エラー
 */
static NJ_INT16 njg_ctrlconv_search_word(NJ_CLASS *iwnn, NJ_CTRLCONV_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message, NJ_DIC_HANDLE handle) {
    NJC_SENTENCE sentence;                            /* 不自然な変換抑制用一時文章 */
    NJ_WORD *tmp_word;                                /* 一時的単語情報ポインタ */
    NJ_UINT8 i;                                       /* 文節数カウンタ */

    /* つながりフラグが立っている場合 */
    if (work->result_phrases[0].word.stem.info4 & NJ_FLG_WORD_STEM_TSUNAGARI) {
        /* 変換補正があるため、自然だと判定し、擬似辞書候補なしと返す */
        return 0;
    }

    /* 1文節、かつ付属語なし */
    if ((work->phrNum == 1) && (NJ_GET_KLEN_FROM_FZK(&(work->result_phrases[0].word)) == 0)) {
        /* 辞書に完全一致なデータがあるため、自然だと判定し、擬似辞書候補なしと返す */
        return 0;
    }

    /* 各文節がユーザー辞書により生成されたかをチェック */
    for (i = 0; i < work->phrNum; i++) {
        tmp_word = &work->result_phrases[i].word;
        if (tmp_word->stem.loc.handle != NULL) {
            if (NJ_GET_DIC_TYPE_EX(tmp_word->stem.loc.type, tmp_word->stem.loc.handle) == NJ_DIC_TYPE_USER) {
                /* ユーザ辞書からの候補があるため、自然だと判定し、擬似辞書候補なしと返す */
                return 0;
            }
        }
    }

    /* 読み文字列長と表記文字列長を初期化 */
    sentence.yomiLen = 0;
    sentence.reprLen = 0;

    /* 文節配列の先頭アドレスを設定 */
    sentence.phrases = &work->result_phrases[0];

    /* 1文節目から全文節まで順番に、不自然な変換がないかをチェック */
    for (i = 0; i < work->phrNum ; i++) {

        tmp_word = &work->result_phrases[i].word;

        /* 評価対象の文節数を設定（1文節目、2文節目、...と順に増やす） */
        sentence.phrNum = i + 1;
        sentence.phrMax = i + 1;

        /* 自立語の長さと付属語の長さを加算 */
        sentence.yomiLen += NJ_GET_YLEN_FROM_STEM(tmp_word) + NJ_GET_YLEN_FROM_FZK(tmp_word);
        sentence.reprLen += NJ_GET_KLEN_FROM_STEM(tmp_word) + NJ_GET_KLEN_FROM_FZK(tmp_word);

        /* 不自然な変換かどうかを判定 */
        if (judge_strange_conversion(&sentence)) {
            /* 不自然な変換と判定されたら、ここで検索を終了 */
            break;
        }
    }

    /* 不自然でない文節数を保存 */
    work->not_strange_phr = i;

    /* 全文節が不自然でない場合は、候補なし */
    if (work->not_strange_phr == work->phrNum) {
        return 0;
    }

    return 1;
}

/**
 * 単語情報の作成
 *
 * @param[in]     work       作業領域
 * @param[in]     message    iWnn←→擬似辞書間でやり取りする情報
 *
 * @retval  1  候補あり
 * @retval  0  候補なし
 */
static NJ_INT16 njg_ctrlconv_get_word_info(NJ_CLASS *iwnn, NJ_CTRLCONV_WORK *work, NJ_PROGRAM_DIC_MESSAGE *message) {
    NJ_WORD     *strange_phr_word;              /* 不自然な部分の単語情報ポインタ */
    NJ_UINT16   len;                            /* 各種文字列長 */
    NJ_UINT16   fpos, bpos;                     /* 品詞情報 */
    NJ_UINT16   ylen, klen, ilen;               /* 品詞情報 */
    NJ_UINT8    i;                              /* 文節数カウンタ */

    /* ひらがな部分の情報設定 */
    strange_phr_word = &(work->result_phrases[work->not_strange_phr].word);

    len = nj_strlen(strange_phr_word->yomi);
    fpos = njd_r_get_hinsi(iwnn->dic_set.rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_F);  /* 前品詞：擬似 の品詞番号取得 */
    bpos = njd_r_get_hinsi(iwnn->dic_set.rHandle[NJ_MODE_TYPE_HENKAN], NJ_HINSI_GIJI_B);  /* 後品詞：擬似 の品詞番号取得 */

    work->result_phrases[work->not_strange_phr].operation_id = 0;
    strange_phr_word->stem.info1 = 0;
    strange_phr_word->stem.info2 = 0;
    strange_phr_word->stem.hindo = 0;
    strange_phr_word->stem.type = NJ_TYPE_UNDEFINE;
    strange_phr_word->stem.info3 = 0;
    strange_phr_word->stem.info4 = 0;
    strange_phr_word->stem.input_len = 0;
    strange_phr_word->stem.dummy = 0;
    strange_phr_word->stem.diff = 0;
    strange_phr_word->fzk.info1 = 0;
    strange_phr_word->fzk.info2 = 0;
    strange_phr_word->fzk.hindo = 0;

    strange_phr_word->stem.loc.handle = NULL;
    strange_phr_word->stem.loc.type = NJ_DIC_H_TYPE_NORMAL;
    for (i = 0; i < NJ_MAX_EXT_AREA; i++) {
        strange_phr_word->stem.loc.ext_area[i] = NULL;
    }
    for (i = 0; i < NJ_MAX_ADDITIONAL_INFO; i++) {
        strange_phr_word->stem.loc.add_info[i] = NULL;
    }
    strange_phr_word->stem.loc.current = 0;
    strange_phr_word->stem.loc.top = 0;
    strange_phr_word->stem.loc.bottom = 0;
    strange_phr_word->stem.loc.current_cache = 0;
    strange_phr_word->stem.loc.current_info = 0x10;  /* num=1, offset = 0    */
    strange_phr_word->stem.loc.status = NJ_ST_SEARCH_NO_INIT;
    strange_phr_word->stem.loc.diff = 0;
    for (i = 0; i < NJ_MAX_ATTR_SIZE; i++) {
        strange_phr_word->stem.loc.attr[i] = 0x00000000;
    }
    for (i = 0; i < NJ_MAX_PHR_CONNECT; i++) {
        strange_phr_word->stem.loc.relation[i] = 0;
    }
    strange_phr_word->fzk.loc.handle = NULL;
    strange_phr_word->fzk.loc.current = 0;
    strange_phr_word->fzk.loc.top = 0;
    strange_phr_word->fzk.loc.conv_pos = 0;
    strange_phr_word->fzk.loc.conv_len = 0;

    /* 使用入力文字配列長を格納 */
    NJ_SET_INPUT_LEN_TO_STEM(strange_phr_word, (NJ_UINT8)len);

    work->result_phrases[work->not_strange_phr].operation_id = (NJ_OP_CONVERT | NJ_FUNC_SEARCH | NJ_DIC_GIJI);
    NJ_SET_YLEN_TO_STEM(strange_phr_word, len);
    NJ_SET_KLEN_TO_STEM(strange_phr_word, len);
    NJ_SET_FPOS_TO_STEM(strange_phr_word, fpos);
    NJ_SET_BPOS_TO_STEM(strange_phr_word, bpos);
    NJ_SET_TYPE_TO_STEM(strange_phr_word, NJ_TYPE_HIRAGANA);
    NJ_SET_FREQ_TO_STEM(strange_phr_word, GIJI_GETSCORE(len));

    /* 残りの不自然な文節を一文節として扱うため、不自然な文節の二文節目以降を初期化 */
    for (i = work->not_strange_phr + 1; i < work->phrNum; i++) {
        njd_init_word(&(work->result_phrases[i].word));
    }

    /* 残りの不自然な文節を一文節として扱うため、合計文節数を自然な文節数 + 1に設定 */
    work->phrNum = work->not_strange_phr + 1;

    /* 自然な各文節のoperation_idを設定 */
    for (i = 0; i < work->not_strange_phr; i++) {
        work->result_phrases[i].operation_id |= NJ_OP_ANALYZE;
        work->result_phrases[i].operation_id |= NJ_FUNC_GET_GIJI;
    }

    /* 各自立語情報を登録 */
    ylen = 0;
    klen = 0;
    ilen = 0;
    for (i = 0; i < work->phrNum; i++) {
        strange_phr_word = &(work->result_phrases[i].word);
        ylen += NJ_GET_YLEN_FROM_STEM(strange_phr_word);
        klen += NJ_GET_KLEN_FROM_STEM(strange_phr_word);
        ilen += NJ_GET_INPUT_LEN_FROM_STEM(strange_phr_word);
    }
    NJ_SET_YLEN_TO_STEM(message->word, ylen);
    NJ_SET_KLEN_TO_STEM(message->word, klen);
    NJ_SET_INPUT_LEN_TO_STEM(message->word, (NJ_UINT8)ilen);

    NJ_SET_FPOS_TO_STEM(message->word, NJ_GET_FPOS_FROM_STEM(&(work->result_phrases[0].word)));
    NJ_SET_BPOS_TO_STEM(message->word, NJ_GET_BPOS_FROM_STEM(&(work->result_phrases[work->not_strange_phr].word)));

    NJ_SET_TYPE_TO_STEM(message->word, NJ_TYPE_UNDEFINE);
    NJ_SET_DIFF_TO_STEM(message->word, NJ_DIFF_CTRLCONV);
    NJ_SET_FREQ_TO_STEM(message->word, message->location->cache_freq);

    /* 検索カーソルを設定 */
    message->word->stem.loc = message->location->loct;


    return 1;
}


/**
 * 候補文字列取得
 *
 * @param[in]  iwnn     解析情報クラス
 * @param[in]  request  iWnnからの処理要求
 * @param[in]  work     作業領域
 * @param[in]  word     文節情報
 * @param[out] string   文字列格納バッファ
 * @param[in]  str_size 格納バッファサイズ
 *
 * @return  格納文字列の文字配列長
 */
static NJ_INT16 njg_ctrlconv_get_string(NJ_CLASS *iwnn, NJ_UINT16 request, NJ_CTRLCONV_WORK *work, NJ_WORD *word, NJ_CHAR *string, NJ_UINT16 str_size) {
    NJ_INT16    ret;            /* 関数戻り値 */
    NJ_UINT16   buf_size;       /* 格納バッファサイズ */
    NJ_CHAR     *get_str_start; /* 文字列を取得する開始位置を示すポインタ */
    NJ_UINT16   i;              /* ループカウンタ */

    /* 文字列操作開始位置と格納バッファサイズを設定 */
    get_str_start = string;
    buf_size = str_size;

    if (request == NJG_OP_GET_STRING) {
        /* 各文節目の表記文字列を取得 */
        for (i = 0; i < work->phrNum; i++) {
            ret = njc_get_candidate(iwnn, &(work->result_phrases[i]), get_str_start, buf_size);
            if (ret <= 0) {
                /* 戻り値がエラー値であるため、上位に返却 */
                return ret; /* NCH */
            }

            get_str_start += ret;
            buf_size -= (ret * sizeof(NJ_CHAR));
        }

    }
    else {
        /* 読み文字列を取得 */
        for (i = 0; i < work->phrNum; i++) {
            ret = njc_get_stroke(iwnn, &(work->result_phrases[i]), get_str_start, buf_size);
            if (ret <= 0) {
                /* 戻り値がエラー値であるため、上位に返却 */
                return ret; /* NCH */
            }
            get_str_start += ret;
            buf_size -= (ret * sizeof(NJ_CHAR));
        }
    }

    /* 上限範囲チェックは候補取得時に実施済みのため不要 */
    return nj_strlen(string);
}

/**
 * calc_judgement_value 連文節解析
 *
 * @param[in, out] strange : 加算結果
 * @param[in]      add     : 加算する数
 * @param[in]      multi   : 加算前に乗算する数
 *
 */
static void calc_judgement_value(JUDGEMENT_VALUE *strange, const JUDGEMENT_VALUE *add, NJ_INT32 multi) {
    NJ_INT32 num_buf;
    NJ_INT8 i, j;
    NJ_UINT8 add_sign;

    add_sign = add->sign;
    if (multi < 0) {
        /* multiが負になるなら、addとmultiの符号を反転させる */
        multi = ((-1) * multi);  /*NCH*/
        add_sign = !add_sign;    /*NCH*/
    }

    if (strange->sign == add_sign) {
        /* strangeとaddが同符号の場合、数字部分は加算される */
        for (i = VALUE_ARRAY_NUM - 1; i >= 0; i--) {
            /* vec[i] * coef[i] */
            strange->value[i] = (strange->value[i] + (add->value[i] * multi));
            /* 桁上がりのケース */
            if ((strange->value[i] >= VALUE_LIMIT) && (i > 0)) {
                /* 桁上がりの数を１つ上の桁に加算 */
                strange->value[i - 1] = (strange->value[i - 1] + (strange->value[i] / VALUE_LIMIT));
                /* 同桁に残る数(余り) */
                strange->value[i] = (strange->value[i] % VALUE_LIMIT);
            }
        }
    } else {
        /* strangeとaddが異なる符号の場合、数字部分は減算される */
        for (i = VALUE_ARRAY_NUM - 1; i >= 0; i--) {
            /* vec[i] * coef[i] */
            strange->value[i] = (strange->value[i] - (add->value[i] * multi));
            /* 減算で数字部分が負の数になった場合、数字部分を正の数になるよう修正する */
            if (strange->value[i] < 0) {
                if (i == 0) {
                    /* 最上位桁が負になる場合、符号を反転させる */
                    strange->sign = !(strange->sign);
                    /* 最上位の符号を反転させ、下の桁に繰り下がり */
                    strange->value[0] = (((-1) * strange->value[0]) - 1);
                    for (j = 1; j < VALUE_ARRAY_NUM; j++) {
                        /* 上の桁から繰り下がりして減算 */
                        num_buf = (VALUE_LIMIT - strange->value[j]);
                        /* 下の桁に繰り下がり */
                        strange->value[j] = (num_buf - 1);
                    }
                    /* 最後の桁で余分に繰り下がりした値を元に戻す */
                    strange->value[VALUE_ARRAY_NUM - 1]++;
                } else {
                    /* 最上位以外の桁が負の場合、上の桁から繰り下がりする */
                    num_buf = ((((-1) * strange->value[i]) / VALUE_LIMIT) + 1);
                    strange->value[i] = (strange->value[i] + (num_buf * VALUE_LIMIT));
                    strange->value[i - 1] = (strange->value[i - 1] - num_buf);
                }
            }
        }
    }
}

/**
 * judge_strange_conversion 連文節解析
 *
 * @param[in]  sentence : 解析対象の連文節
 * @param[in]  score    : 連文節変換時のコスト
 *
 * @return 0  適切な連文節
 * @return 1  不適切な連文節
 */
static NJ_INT8 judge_strange_conversion(NJC_SENTENCE *sentence) {
    JUDGEMENT_VALUE result = intercept; /* 切片を予め追加 */
    NJ_INT32  vec[COEF_LEN];
    NJ_UINT16 min_yomi_len = sentence->yomiLen;
    NJ_UINT16 tmp_yomi_len = 0;
    NJ_UINT8  i;

    /* 最小読み文字列数を取得 */
    for (i = 0; i < sentence->phrNum; i++) {
        /* 読みの文字列数を取得 */
        tmp_yomi_len = RLT_GETYOMILEN(&(sentence->phrases[i]));
        if (min_yomi_len > tmp_yomi_len) {
            min_yomi_len = tmp_yomi_len;
        }
    }

    /* 係数と乗算するベクトルを求める */
    vec[0] = sentence->yomiLen;
    vec[1] = min_yomi_len;
    vec[2] = sentence->reprLen;
    vec[3] = sentence->yomiLen / sentence->phrNum;
    vec[4] = sentence->reprLen / sentence->phrNum;

    /* vec[i] * coef[i] */
    for (i = 0; i < COEF_LEN; i++) {
        calc_judgement_value(&result, &coefficient[i], vec[i]);
    }

    /* 0(正の数):不適切な連文節, 1(負の数):適切な連文節 */
    return !(result.sign);
}
