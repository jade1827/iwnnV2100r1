/**
 * @file
 *   マルチスレッド版変換エンジン定義定義（共通編）
 *
 * @author
 *   Copyright (C) OMRON DIGITAL Co., Ltd. 2008-2026 All Rights Reserved.
 */
#ifndef NJX_LIB_H
#define NJX_LIB_H

/************************************************/
/*              define  宣  言                  */
/************************************************/
/** 形態素解析結果読み取得時の最大候補数 */
#define NJ_MAX_YOMI_STRING 50

#define NJD_MAX_CONNECT_CNT     6

#define NJ_HINDO_UNDO_DATA_SIZE_WORD_ID 4
#define NJ_HINDO_UNDO_DATA_SIZE_PRE_HINDO 1
/************************************************/
/*           インクルードファイル               */
/************************************************/
#include "njc.h"

/**********************************************/
/* 入力補正作業領域構造体宣言             */
/**********************************************/
/**
 * 補正読み情報
 */
typedef struct {
    /**
     * 補正読みデータ
     *
     * 上位2bit
     * - 同一読み単語数
     * 下位6bit
     * - 補正読み単語の先頭単語ID
     */
    NJ_UINT32 correct_value[NJ_SEARCH_CACHE_SIZE];
    NJ_UINT8  correct_type[NJ_SEARCH_CACHE_SIZE];    /**< 補正タイプ */
    NJ_UINT16 correct_count;                         /**< 補正読み数 */
#define NJ_CORRECT_TYPE_NONE 0    /**< 補正タイプ：補正なし */
#define NJ_CORRECT_TYPE_YOMI 1    /**< 補正タイプ：類似読み */
#define NJ_CORRECT_TYPE_DB   2    /**< 補正タイプ：誤入力DB */
} NJ_CORRECT_INFO;

/**
 * ハッシュテーブル情報
 */
typedef struct {
    /**
     * ハッシュテーブル集合
     *
     * ハッシュ値とハッシュデータ(類似読み情報)オフセットの
     * 組み合わせがテーブル数分続く
     */
    NJ_UINT32* hash_tables;
    NJ_UINT16  table_num;    /**< ハッシュテーブル数 */
} NJ_HASH_TABLE_INFO;

/**
 * 類似読みデータからの1次解析結果格納領域
 */
typedef struct {
    NJ_UINT8* value_addr;    /**< サブデータ内のアドレス */
    NJ_UINT16 value_num;     /**< 検出数 */
} NJ_MATCH_VALUE;

/**
 * マッチ数算出ワーク領域
 */
typedef struct {
    NJ_UINT32 offset;       /**< 類似読み情報のオフセット */
    NJ_UINT16 match_num;    /**< 検出数 */
} NJ_CORRECT_WORK;

/**
 * 類似読み検索用作業領域
 */
typedef struct {
#define NJ_HASH_SIZE    256    /**< 入力補正 類似読み検索ハッシュ数 */
    NJ_HASH_TABLE_INFO hash_table_info[NJ_HASH_SIZE];          /**< ハッシュテーブル */
    NJ_MATCH_VALUE     match_list[NJ_MAX_LEN + 1];             /**< 1次解析結果 */
    NJ_CORRECT_WORK    correct_work1[NJ_CORRECT_WORK_SIZE];    /**< マッチ数算出ワーク領域1 */
    NJ_CORRECT_WORK    correct_work2[NJ_CORRECT_WORK_SIZE];    /**< マッチ数算出ワーク領域2 */
} NJ_CORRECT_YOMI_WORK;

/**
 * 入力補正作業領域
 */
typedef struct {
#define NJ_GRAM_LEN    2    /**< 入力補正 分割文字列文字数 */
    union {
        NJ_CORRECT_YOMI_WORK correct_yomi_work;                         /**< 類似読み検索用 */
        NJ_UINT16            diff_work[NJ_MAX_LEN + 1][NJ_MAX_LEN + 1]; /**< 補正差分算出用 */
    } work;
    NJ_CORRECT_INFO    correct_info;                           /**< 補正読み情報 */
    NJ_UINT8*          sub_data_handle;                        /**< 類似読みサブデータハンドル */
    NJ_UINT8           converted_str[(NJ_MAX_LEN + NJ_TERM_LEN) * sizeof(NJ_CHAR)]; /**< 内部コード変換後の入力文字列 */
    NJ_UINT8           split_str[NJ_MAX_LEN + 1][NJ_GRAM_LEN * sizeof(NJ_CHAR)]; /**< 分割後の入力文字列(内部コード) */
} NJ_CORRECT_CLASS;

/** 入力補正機能 最小入力文字配列要素数 */
#define NJ_MIN_CORRECT_INPUT_CHAR_NUM    2
/** 補正差分(誤入力DB候補) */
#define NJ_DIFF_CORRECT_DB (-1)

/** 助詞補完予測差分 */
#define NJ_DIFF_PCP_GIJI (-2)

/** 記号交じり予測差分 */
#define NJ_DIFF_SMP_GIJI (-3)

/** 記号交じり予測(学習候補含む)差分 */
#define NJ_DIFF_SMP_GIJI_LEARN (-4)

/** 不自然な変換抑制差分 */
#define NJ_DIFF_CTRLCONV (-5)

/** 定型表現予測差分 */
#define NJ_DIFF_FEP_GIJI (-6)

/**********************************************/
/* 学習辞書系構造体宣言                       */
/**********************************************/
/**
 * 登録単語情報
 */
typedef struct {
    NJ_UINT32 attr[NJ_MAX_ATTR_SIZE];                   /**< 単語の状況属性フラグ */
    NJ_UINT16 f_hinsi;                                  /**< 単語の前品詞番号 */
    NJ_UINT16 b_hinsi;                                  /**< 単語の後品詞番号 */
    NJ_UINT16 stem_b_hinsi;                             /**< 単語の自立語部分の後品詞番号 */
    NJ_CHAR   yomi[NJ_MAX_LEN +NJ_TERM_LEN];            /**< 単語の読み文字列 */
    NJ_CHAR   hyouki[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];  /**< 単語の候補文字列 */
    NJ_CHAR   additional[NJ_MAX_ADDITIONAL_LEN + NJ_TERM_LEN];  /**< 単語の付加情報文字列 */
    NJ_UINT8  yomi_len;                                 /**< 単語の読み文字配列要素数 */
    NJ_UINT8  hyouki_len;                               /**< 単語の候補文字配列要素数 */
    NJ_UINT8  additional_len;                           /**< 単語の付加情報文字配列要素数 */
    NJ_UINT8  fzk_yomi_len;                             /**< 単語の付属語部分の読み文字列配列要素数 */
    NJ_UINT8  fzk_hyouki_len;                           /**< 単語の付属語部分の候補文字列配列要素数 */
} NJ_LEARN_WORD_INFO;


/**
 * 学習辞書キュー構造
 */
typedef struct word_que {
    NJ_UINT16  entry;           /**< キューエントリ番号 */
    NJ_UINT16  mae_hinsi;       /**< 前品詞 */
    NJ_UINT16  ato_hinsi;       /**< 後品詞 */
    NJ_UINT8   type;            /**< キューのタイプ。QUE_TYPE_xxxx*/
    NJ_UINT8   yomi_len;        /**< 読みの文字配列要素数 */
    NJ_UINT8   hyouki_len;      /**< 表記の文字配列要素数 */
    NJ_UINT8   yomi_byte;       /**< 読みのバイト数 */
    NJ_UINT8   hyouki_byte;     /**< 表記のバイト数 */
    NJ_UINT8   next_flag;       /* 前のキューからの続きかどうか */
} NJ_WQUE;

/**********************************************/
/* 同表記処理系構造体宣言                     */
/**********************************************/
/**
 * 同表記削除用バッファ管理(全候補取得用)
 */
typedef struct {
    /** ワーク領域 */
    NJ_CHAR work[(NJ_MAX_RESULT_LEN + NJ_TERM_LEN) * (NJ_MAX_CANDIDATE + 1)];
    /** ワーク領域利用フラグ */
    NJ_UINT8 use_flag[NJ_MAX_CANDIDATE + 1];
    /** 現在位置 */
    NJ_INT16 current;
    /** 最大使用インデックス */
    NJ_INT16 max_index;
    /** バッファ内表記数 */
    NJ_INT16 count;
} NJ_WORK_BUF;

/**
 * 同よみ削除用バッファ管理(読み取得用)
 */
typedef struct {
    /** ワーク領域 */
    NJ_CHAR work[(NJ_MAX_LEN + NJ_TERM_LEN) * (NJ_MAX_YOMI_STRING + 1)];
    /** 現在位置 */
    NJ_INT16 current;
} NJ_YOMI_BUF;

/**********************************************/
/* 定型表現予測用 定数・構造体宣言            */
/**********************************************/

/**
 * 定型表現予測擬似候補最大取得数
 * 最低値：1
 * 最大値：15
 */
#ifndef NJ_FEP_MAX_RESULT_NUM
#define NJ_FEP_MAX_RESULT_NUM 15
#endif /* NJ_FEP_MAX_RESULT_NUM */

 /**
  * 定型表現予測擬似辞書ワークエリア
  */
typedef struct {
    NJ_CURSOR   left_cursor;                                                                  /* 検索カーソル(繋がり元) */
    NJ_CURSOR   right_cursor[NJ_MAX_RELATION_SEGMENT];                                        /* 検索カーソル(繋がり先) */
    NJ_LEARN_WORD_INFO fep_selection_data[NJ_MAX_RELATION_SEGMENT];                           /* 前確定情報への単語情報登録用 */
    NJ_RESULT   r_result[NJ_FEP_MAX_RESULT_NUM][NJ_MAX_RELATION_SEGMENT + 1];                 /* 前確定情報設定用の処理結果構造(確定した定型表現予測擬似候補を保持) */
    NJ_CHAR     fep_result_yomi[NJ_FEP_MAX_RESULT_NUM][NJ_MAX_LEN + NJ_TERM_LEN];             /* 定型表現予測擬似候補 読み文字列 確定 */
    NJ_CHAR     fep_result_hyoki[NJ_FEP_MAX_RESULT_NUM][NJ_MAX_RESULT_LEN + NJ_TERM_LEN];     /* 定型表現予測擬似候補 表記文字列 確定 */
    NJ_HINDO    fep_cache_freq[NJ_FEP_MAX_RESULT_NUM];                                        /* 定型表現予測擬似候補 単語(繋がり先)の頻度値 */
    NJ_UINT32   count;                                                                        /* 定型表現予測擬似候補 検索結果保存件数 */
    NJ_UINT16   fep_stem_f_hinsi[NJ_FEP_MAX_RESULT_NUM];                                      /* 定型表現予測擬似候補 単語(繋がり元)の自立語前品詞番号 */
    NJ_UINT16   fep_stem_b_hinsi[NJ_FEP_MAX_RESULT_NUM];                                      /* 定型表現予測擬似候補 単語(繋がり先)の自立語後品詞番号 */
    NJ_UINT16   fep_fzk_f_hinsi[NJ_FEP_MAX_RESULT_NUM];                                       /* 定型表現予測擬似候補 単語(繋がり元)の付属語前品詞番号 */
    NJ_UINT16   fep_fzk_b_hinsi[NJ_FEP_MAX_RESULT_NUM];                                       /* 定型表現予測擬似候補 単語(繋がり先)の付属語後品詞番号 */
    NJ_UINT16   fep_use_input_len[NJ_FEP_MAX_RESULT_NUM];                                     /* 定型表現予測擬似候補 使用入力文字列長       */
    NJ_UINT16    input_used_yomi_len;                                                         /* 現在使用文字列長 */
    NJ_UINT8    fep_phrase_count[NJ_FEP_MAX_RESULT_NUM];                                      /* 定型表現予測擬似候補 文節数保持用 */
} NJ_FEP_WORK;

/**********************************************/
/* 助詞補完予測用 定数・構造体宣言            */
/**********************************************/

/**
 * 助詞補完予測擬似候補最大取得数
 */
#ifndef NJ_PCP_MAX_RESULT_NUM
#define NJ_PCP_MAX_RESULT_NUM 2
#endif /* NJ_PCP_MAX_RESULT_NUM */

/**
 * 助詞補完予測擬似辞書ワークエリア
 */
typedef struct {
    NJ_CURSOR   cursor;                                                             /* 検索カーソル */
    NJ_DIC_SET  dic_set;                                                            /* 辞書セット */
    NJ_RESULT   pcp_result[NJ_PCP_MAX_RESULT_NUM];                                  /* 助詞補完予測処理結果 */
    NJ_RESULT   prev_pcp_temp_result;                                               /* 助詞補完前変換候補 一時バッファ */
    NJ_RESULT   prev_pcp_fixed_result;                                              /* 助詞補完前変換候補 確定バッファ */
    NJ_UINT32   count;                                                              /* 検索結果保存件数 */
    NJ_UINT16   prev_analyze_yomi_len;                                              /* 前回解析時の読み文字列長 */
    NJ_CHAR     prev_pcp_temp_yomi[NJ_MAX_LEN + NJ_TERM_LEN];                       /* 助詞補完前読み文字列 一時バッファ */
    NJ_CHAR     prev_pcp_fixed_yomi[NJ_MAX_LEN + NJ_TERM_LEN];                      /* 助詞補完前読み文字列 確定バッファ */
} NJ_PCP_WORK;

/**********************************************/
/* 不自然な変換抑制用 定数・構造体宣言 */
/**********************************************/

 /**
  * 不自然な変換抑制擬似候補最大文節数
  */
#ifndef NJ_CTRLCONV_MAX_PHR_NUM
#define NJ_CTRLCONV_MAX_PHR_NUM 10
#endif /* NJ_CTRLCONV_MAX_PHR_NUM */

 /**
  * 不自然な変換抑制擬似辞書ワークエリア
  */
typedef struct {
    NJ_RESULT   result_phrases[NJ_CTRLCONV_MAX_PHR_NUM];    /* 不自然な変換抑制結果文節 */
    NJ_UINT16   phrNum;                                     /* 不自然な変換抑制結果文節数 */
    NJ_UINT8    not_strange_phr;                            /* 自然な文節数 */
} NJ_CTRLCONV_WORK;

/**********************************************/
/* 記号交じり予測用 定数・マクロ・構造体宣言  */
/**********************************************/
#define NJ_SMP_TARGET_SYMBOL_SPACE   0x2000  /* 記号交じり予測指定記号：半角スペースU+0020 */

#define NJ_SMP_TARGET_SYMBOL_LEN   1   /* 記号交じり予測指定記号の文字列長 */
#define NJ_MAX_SMP_BUF_1ST        20   /* 記号交じり予測用バッファリング最大数(繋がり元候補・1文節目) */
#define NJ_MAX_SMP_BUF_2ND       200   /* 記号交じり予測用バッファリング最大数(繋がり先候補・2文節目) */
#define NJ_MAX_SMP_PHRASE          2   /* 記号交じり予測の最大文節数 */
#define NJ_SMP_PROC_START_LEN      2   /* 記号交じり予測の開始文字数 */
#define NJ_SMP_CLEAR_BUF_DIFF_LEN  2   /* 記号交じり予測のバッファクリア差分 */

#define NJEX_SMP_SET_1ST_IDX(s,v)  ((s) = ((s) & 0x0000FFFF) | (NJ_UINT32)(((NJ_UINT32)(v) << 16) & 0x00FF0000))
#define NJEX_SMP_SET_2ND_IDX(s,v)  ((s) = ((s) & 0xFFFF0000) | (NJ_UINT32)((v) & 0x0000FFFF))
#define NJEX_SMP_GET_1ST_IDX(s)  (NJ_INT16)(((s) & 0x00FF0000) >> 16)
#define NJEX_SMP_GET_2ND_IDX(s)  (NJ_INT16)((s) & 0x0000FFFF)

/**
 * 記号交じり予測擬似辞書ワークエリア
 */
typedef struct {
    NJ_CURSOR   cursor;                                      /**< 検索カーソル */
    NJ_LEARN_WORD_INFO  lword;                               /**< 繋がり検索用の単語情報 */
    NJ_RESULT   lresult[NJ_MAX_SMP_PHRASE];                  /**< 学習用の処理結果構造 */
    NJ_RESULT   smp_buf_cand_1st[NJ_MAX_SMP_BUF_1ST];        /**< 繋がり元(1文節目)候補情報バッファ */
    NJ_RESULT   smp_buf_cand_2nd[NJ_MAX_SMP_BUF_2ND];        /**< 繋がり先(2文節目)候補情報バッファ */
    NJ_WORK_BUF smp_workbuf;                                 /**< 重複候補削除用バッファ(表記用) */
    NJ_UINT16   smp_buf_cand_1st_count;                      /**< (1文節目)検索結果保存件数 */
    NJ_UINT16   smp_buf_cand_2nd_count;                      /**< (2文節目)検索結果保存件数 */
    NJ_UINT16   smp_next_idx[NJ_MAX_SMP_BUF_1ST];            /**< 繋がり元に対する繋がり先候補の終端インデックス */
    NJ_UINT8    smp_buf_cand_2nd_chk[NJ_MAX_SMP_BUF_2ND];    /**< 生成候補チェック用領域 */
} NJ_SMP_WORK;

/**********************************************/
/* 正規表現用 定数・構造体宣言                */
/**********************************************/

/* 正規表現パターン文字列最大文字数 */
#ifndef NJ_REG_MAX_PATTERN_LEN
#define NJ_REG_MAX_PATTERN_LEN    512
#endif /* NJ_REG_MAX_PATTERN_LEN */

/* 構文木の最大ノード数 */
#ifndef NJ_REG_MAX_NODE_NUM
#define NJ_REG_MAX_NODE_NUM    ((NJ_REG_MAX_PATTERN_LEN * 2) - 1)
#endif /* NJ_REG_MAX_NODE_NUM */

/* NFAの最大状態数 */
#ifndef NJ_REG_MAX_NSTATE
#define NJ_REG_MAX_NSTATE            ((NJ_REG_MAX_PATTERN_LEN * 2) + 1)
#endif /* NJ_REG_MAX_NSTATE */

/* NFAの最大状態遷移数 */
#ifndef NJ_REG_MAX_NFA_TRANSITION
#define NJ_REG_MAX_NFA_TRANSITION    ((NJ_REG_MAX_PATTERN_LEN / 2) * 5)
#endif /* NJ_REG_MAX_NFA_TRANSITION */

/* 1文字のサイズ(サロゲートペア文字を考慮) */
#define NJ_REG_CHAR_SIZE    2

/**
 *  構文木のノード情報
 */
typedef struct {
    union {
        NJ_CHAR c[NJ_REG_CHAR_SIZE];    /* 文字(NJ_REG_OPERATION_CHAR)で使用 */
        struct {
            NJ_CHAR lower;    /* 下限 */
            NJ_CHAR upper;    /* 上限 */
        } range;                        /* 範囲指定(NJ_REG_OPERATION_RANGE)で使用 */
        struct {
            NJ_INT16 left;    /* 左の子 */
            NJ_INT16 right;   /* 右の子 */
        } children;                     /* 子ノードのインデックス(上記以外で使用)
                                           配列のでnodeの要素番号を格納する */
    } info;
    NJ_UINT8 operation;    /* このノードの操作
                              NJ_REG_OPERATION_*のいずれかを格納する */
} NJ_REG_TREE_NODE;

/**
 *  構文木の情報
 */
typedef struct {
    NJ_REG_TREE_NODE node[NJ_REG_MAX_NODE_NUM];    /* ノードのリスト */
    NJ_CHAR *current_pattern_pos;                /* 解析中パターン文字列位置 */
    NJ_UINT16 node_count;                          /* ノードの数 */
    NJ_INT16  tree_top;                            /* 構文木の頂点 */
    NJ_CHAR   token_char[NJ_REG_CHAR_SIZE];        /* 解析中トークンの文字 */
    NJ_UINT8  current_token;                       /* 解析中トークン */
} NJ_REG_TREE;

/**
 *  NFA状態遷移情報
 */
typedef struct {
    NJ_CHAR  c[NJ_REG_CHAR_SIZE];    /* 通常の文字    ：要素0に文字コード
                                        サロゲートペア：要素0,1に文字コード
                                        範囲指定      ：要素0に下限、要素1に上限 */
    NJ_INT16 to;                     /* 遷移先のNFA状態(インデックス)
                                        配列nstateの要素番号を格納する */
    NJ_INT16 next_index;             /* 次のデータのインデックス
                                        配列nfa_transitionの要素番号を格納する */
} NJ_REG_NFA_TRANSITION;

/**
 * NFA情報
 */
typedef struct {
    NJ_REG_NFA_TRANSITION nfa_transition[NJ_REG_MAX_NFA_TRANSITION];
    /* NFA状態遷移リスト */
    NJ_INT16 nstate[NJ_REG_MAX_NSTATE];    /* 各NFA状態の先頭データインデックス
                                              配列nfa_transitionの要素番号を格納する */
    NJ_UINT16 nfa_transition_count;        /* NFA状態遷移の数 */
    NJ_UINT16 nstate_num;                  /* NFAの状態数 */
} NJ_REG_NFA;

/* NFA状態集合に必要なバイト数 */
#define NJ_REG_NSTATE_SET_SIZE              (NJ_REG_MAX_NSTATE / 8)

/* DFAの最大状態数 */
#ifndef NJ_REG_MAX_DSTATE
#define NJ_REG_MAX_DSTATE                   (NJ_REG_MAX_NSTATE)
#endif /* NJ_REG_MAX_DSTATE */

/* DFAの最大状態遷移数 */
#ifndef NJ_REG_MAX_DFA_TRANSITION
#define NJ_REG_MAX_DFA_TRANSITION           2000
#endif /* NJ_REG_MAX_DFA_TRANSITION */

/* NFA状態集合の最大遷移数 */
#ifndef NJ_REG_MAX_NSTATE_SET_TRANSITION
#define NJ_REG_MAX_NSTATE_SET_TRANSITION    (NJ_REG_MAX_PATTERN_LEN)
#endif /* NJ_REG_MAX_NSTATE_SET_TRANSITION */

/**
 * NFA状態集合
 */
typedef struct {
    NJ_UINT8 nstate_set[NJ_REG_NSTATE_SET_SIZE];    /* ビットベクトルで表現 */
} NJ_REG_NSTATE_SET;

/**
 * NFA状態集合の遷移情報
 */
typedef struct {
    NJ_CHAR  c[NJ_REG_CHAR_SIZE];    /* 通常の文字    ：要素0に文字コード
                                        サロゲートペア：要素0,1に文字コード
                                        範囲指定      ：要素0に下限、要素1に上限 */
    NJ_REG_NSTATE_SET to;            /* 遷移先のNFA状態集合 */
    NJ_INT16 next_index;             /* 次のデータのインデックス
                                        配列nstate_set_transitionの要素番号を格納する */
} NJ_REG_NSTATE_SET_TRANSITION;

/**
 * DFA状態
 */
typedef struct {
    NJ_REG_NSTATE_SET nstate_set;      /* このDFA状態が表すNFA状態集合 */
    NJ_INT16 transition_head_index;    /* 遷移先のリスト先頭
                                          配列dfa_transitionの要素番号を格納する */
    NJ_UINT8 visited;                  /* 処理済みなら1 */
    NJ_UINT8 accepted;                 /* 受理状態なら1 */
} NJ_REG_DSTATE;

/**
 * DFAの遷移先リスト要素
 */
typedef struct {
    NJ_CHAR  c[NJ_REG_CHAR_SIZE];    /* 通常の文字    ：要素0に文字コード
                                        サロゲートペア：要素0,1に文字コード
                                        範囲指定      ：要素0に下限、要素1に上限 */
    NJ_INT16 to;                     /* 遷移先のDFA状態
                                        配列dstateの要素番号を格納する */
    NJ_INT16 next_index;             /* 次のデータのインデックス
                                        配列dfa_transitionの要素番号を格納する */
} NJ_REG_DFA_TRANSITION;

/**
 * DFA情報
 */
typedef struct {
    NJ_REG_NSTATE_SET_TRANSITION nstate_set_transition[NJ_REG_MAX_NSTATE_SET_TRANSITION];
    /* NFA状態集合遷移リスト */
    NJ_REG_DFA_TRANSITION dfa_transition[NJ_REG_MAX_DFA_TRANSITION];
    /* DFA状態遷移リスト */
    NJ_REG_DSTATE dstate[NJ_REG_MAX_DSTATE];    /* DFA状態のリスト */
    NJ_REG_NSTATE_SET initial_nstate_set;       /* DFA初期状態のNFA状態集合 */
    NJ_UINT16 nstate_set_transition_count;      /* NFA状態集合遷移の数 */
    NJ_UINT16 dfa_transition_count;             /* DFA状態遷移の数 */
    NJ_UINT16 dstate_num;                       /* DFAの状態数 */
} NJ_REG_DFA;

/* 構文木生成を再帰的に処理するためのスタックサイズ */
#define NJ_REG_PARSE_STACK_SIZE    (NJ_REG_MAX_PATTERN_LEN * 2)

/**
 * 構文木生成を再帰的に処理するための情報構造体
 */
typedef struct {
    NJ_INT16 index;    /* 後続処理のために保存するインデックス */
    NJ_UINT8 type;     /* 後続処理タイプ */
} NJ_REG_PARSE_STACK_INFO;

/**
 * 構文木生成を再帰的に処理するための作業領域
 */
typedef struct {
    NJ_REG_PARSE_STACK_INFO elements[NJ_REG_PARSE_STACK_SIZE];
    NJ_UINT16 stack_num;
} NJ_REG_PARSE_STACK;

/* NFA生成を再帰的に処理するためのスタックサイズ */
#define NJ_REG_NFA_STACK_SIZE    NJ_REG_MAX_NSTATE

/**
 * NFA生成を再帰的に処理するための情報構造体
 */
typedef struct {
    NJ_UINT8 operation;
    NJ_INT16 index;
    NJ_INT16 state1;
    NJ_INT16 state2;
    NJ_INT16 entry;
    NJ_INT16 way_out;
} NJ_REG_NFA_STACK_INFO;

/**
 * NFA生成を再帰的に処理するための作業領域
 */
typedef struct {
    NJ_REG_NFA_STACK_INFO elements[NJ_REG_NFA_STACK_SIZE];
    NJ_UINT16 stack_num;
} NJ_REG_NFA_STACK;

/* ε遷移の状態集約処理を再帰的に処理するためのスタックサイズ */
#define NJ_REG_EMPTY_TRANSITION_STACK_SIZE    NJ_REG_MAX_NSTATE

/**
 * ε遷移の状態集約処理を再帰的に処理するための作業領域
 */
typedef struct {
    NJ_INT16  elements[NJ_REG_EMPTY_TRANSITION_STACK_SIZE];
    NJ_UINT16 stack_num;
} NJ_REG_EMPTY_TRANSITION_STACK;

/**
 * 正規表現パターン文字列解析作業領域
 */
typedef struct {
    /* 構文木生成用スタック */
    NJ_REG_PARSE_STACK               parse_stack;
    /* NFA生成用スタック */
    NJ_REG_NFA_STACK                 nfa_stack;
    /* ε遷移解析用スタック */
    NJ_REG_EMPTY_TRANSITION_STACK    empty_transition_stack;
} NJ_REG_WORK;

/**
 * 正規表現処理作業領域
 */
typedef struct {
    /* 入力正規表現パターン文字列 */
    NJ_CHAR input_pattern[NJ_REG_MAX_PATTERN_LEN + NJ_TERM_LEN];
    /* 正規表現パターン文字列内の固定文字列、マッチング時の文字列探索に使用 */
    NJ_CHAR fixed_string[NJ_REG_MAX_PATTERN_LEN + NJ_TERM_LEN];

    NJ_REG_TREE tree;        /* 構文木 */
    NJ_REG_NFA nfa;          /* NFA */
    NJ_REG_DFA dfa;          /* DFA */

    NJ_REG_WORK work;        /* 正規表現パターン文字列解析作業領域 */

    NJ_UINT8 anchor_flag;    /* アンカー文字フラグ */
                             /* 先頭から4bit目を先頭アンカー、末尾bitを末尾アンカーに使用する */
} NJ_REGEXP;

/**********************************************/
/* 解析処理系定数・構造体宣言                 */
/**********************************************/
/**
 * 解析処理ステータス
 */
#define NJ_ANALYZE_INITIAL                      0x0000 /**< 初期設定状態                       */
#define NJ_ANALYZE_AI_YOSOKU                    0x0001 /**< AI予測                             */
#define NJ_ANALYZE_NEXT_YOSOKU                  0x0002 /**< 読みなし予測(繋がり予測)           */
#define NJ_ANALYZE_FORWARD_SEARCH               0x0003 /**< 前方一致解析                       */
#define NJ_ANALYZE_FORWARD_SEARCH_WITH_YOMINASI 0x0004 /**< 前方一致解析(読み無し予測含む)     */
#define NJ_ANALYZE_FORWARD_SEARCH_FEP           0x0005 /**< 前方一致解析(定型表現予測擬似候補) */
#define NJ_ANALYZE_CONVERSION_MULTIPLE          0x0006 /**< 連文節解析                         */
#define NJ_ANALYZE_CONVERSION_SINGLE            0x0007 /**< 1文節解析                          */
#define NJ_ANALYZE_COMPLETE                     0x0008 /**< 全候補解析                         */
#define NJ_ANALYZE_FORWARD_SEARCH_PCP           0x0009 /**< 前方一致解析(助詞補完予測擬似候補) */
#define NJ_ANALYZE_CTRLCONV                     0x000A /**< 不自然な変換抑制                   */
#define NJ_ANALYZE_FORWARD_SEARCH2              0x000B /**< 前方一致解析2                      */
#define NJ_ANALYZE_CORRECT_YOSOKU               0x000C /**< 入力補正予測                       */
#define NJ_ANALYZE_CONVERSION_MULTIPLE_CORRECT  0x000D /**< 連文節解析(入力補正)               */
#define NJ_ANALYZE_COMPLETE_CORRECT             0x000E /**< 全候補解析(入力補正)               */
#define NJ_ANALYZE_COMPLETE_HEAD                0x000F /**< 先頭文節全候補解析                 */
#define NJ_ANALYZE_COMPLETE_GIJI                0x0010 /**< 全候補解析(擬似候補)               */
#define NJ_ANALYZE_END                          0x0011 /**< 解析終了                           */


/**
 * 変換用バッファ
 */
typedef struct {
    NJ_RESULT   single_keep[2];                       /**< 1文節変換結果保持用バッファ */
    NJ_RESULT   multiple_keep[NJ_MAX_RENBUN_CANDIDATE][NJ_MAX_PHRASE];
                                                      /**< 連文節変換結果保持用バッファ */
    NJ_RESULT   multiple_keep_correct[NJ_MAX_PHRASE]; /**< 補正連文節変換結果保持用バッファ */
    NJ_UINT16   single_keep_len;                      /**< 1文節変換結果保持長 */
    NJ_UINT16   multiple_keep_len[NJ_MAX_RENBUN_CANDIDATE];
                                                      /**< 連文節変換結果保持長 */
    NJ_UINT16   multiple_keep_cnt;                    /**< 連文節変換候補数 */
    NJ_UINT16   multiple_keep_correct_len;            /**< 補正連文節変換結果保持長 */
} NJ_ANALYZE_CONV_BUF;

/**
 * 予測変換環境設定
 */
typedef struct {
    /* 解析環境 */
    NJ_DIC_SET  *dics;                  /**< アプリから指定された辞書セット */
    NJ_DIC_SET  search_dics;            /**< 検索用のテンポラリ辞書セット */
    NJ_CURSOR   cursor;                 /**< 辞書引き時の検索カーソル */
    NJ_CHAR     *yomi;                  /**< アプリから指定された読み */
    NJ_UINT16   prev_hinsi;             /**< 前確定候補の後品詞 */
    /* 現状の解析状態 */
    NJ_UINT16   type;                   /**< 解析種別 */
    NJ_UINT8    search_op;              /**< 辞書引き時の検索条件 */
    NJ_ANALYZE_OPTION option;           /**< 予測オプション */
    NJ_CORRECT_OPTION *correct_option;  /**< 入力補正オプション */
    /* 全候補検索用バッファ */
    NJ_ANALYZE_CONV_BUF conv_buf;       /**< 変換バッファ */
    NJ_INT16    level;                  /**< 解析回数(解析種別が変わるごと 0 になる) */
    NJ_UINT16   no;                     /**< 解析結果の候補番号 */
    NJ_UINT16   yomi_len;               /**< 読み長 */
    NJ_UINT16   compound_cnt;           /**< 複合語予測学習候補数 */
    NJ_UINT16   learn_cnt;              /**< 学習辞書からの候補数 */
    NJ_UINT16   forecast_cnt;           /**< 予測候補数 */
    NJ_INT16    previous_selection_cnt; /**< 検索対象の前確定情報件数 */
    NJ_UINT16   divipos;                /**< 逐次単文節変換：文節区切り位置 */
    NJ_UINT8    next_yosoku_first;      /**< 繋がり予測開始フラグ */
} NJ_ANALYZE_ENV;


/**
 * 前確定情報構造体
 */
typedef struct {
    NJ_LEARN_WORD_INFO  selection_data[NJ_MAX_RELATION_SEGMENT];    /**< 保持する前確定情報データ */
    NJ_LEARN_WORD_INFO  next_prediction_lword;                      /**< 作業用前確定情報データ */
    NJ_UINT8            selection_now;                              /**< 直前の前確定情報の位置 */
    NJ_UINT8            count;                                      /**< 保持している前確定情報の件数 */
} NJ_PREVIOUS_SELECTION_INFO;

/**
 * 頻度学習履歴
 */
typedef struct {
    NJ_UINT32 hindo_word_id;  /**< 辞書に登録された単語ID */
    NJ_UINT8  hindo_prevdata; /**< 前回の頻度値 */
} NJ_HINDO_UNDO_DATA;

/**
 * 複合語予測結果保持情報
 */
typedef struct {
    NJ_RESULT result;                        /**< 複合語スタック領域 */
    NJ_UINT8  yomi_toplen;                   /**< 複合語第１語句読み文字列長 */
    NJ_UINT8  yomi_len;                      /**< 複合語読み文字列長 */
    NJ_UINT8  index;                         /**< 複合語のバッファのindex */
#define NJ_CMPDG_BLANK_INDEX          0x00   /**< NJ_CMPDG_RESULT::index 空バッファ */
} NJ_CMPDG_RESULT;

/**
 * 複合語予測情報
 */
typedef struct {
    NJ_CMPDG_RESULT cmpdg_data[NJ_MAX_CMPDG_RESULTS];     /**< 複合語予測結果保持情報 */
    NJ_UINT32       count;                                /**< 複合語のスタック数 */
} NJ_CMPDG_INFO;

/**
 * アンドゥ復旧情報
 */
typedef struct {
    NJ_INT16 restore_index[NJ_MAX_PHRASE];    /**< 確定前の登録インデックス */
    NJ_UINT16 delete_id[NJ_MAX_PHRASE];       /**< 空き領域確保時の削除キューID */
    NJ_UINT8 count;                           /**< 確定情報の文節数 */
    NJ_UINT8 delete_count;                    /**< 空き領域確保時の削除語数 */
    NJ_UINT8 undo_flg;                        /**< アンドゥ確認フラグ */
} NJ_UNDO_RESTORE_INFO;

/**
 *  iWnn解析情報クラス
 */
typedef struct {
    /**
     *  頻度学習カウンタ
     */
    NJ_UINT8 iwnn_now;

    /**********************************************/
    /*  mmapi.c                                   */
    /**********************************************/
    /**
     *  読み取得時のフラグ
     *
     * - 0   : 未取得
     * - 1～ : 取得回数
     * - nj_get_wordが正常終了すれば、1になる
     */
    NJ_UINT8 mm_yomi_search_index;

    /** mm_get_yomi API 保持付属語文字配列長 */
    NJ_UINT8 mm_yomi_fzk_len;

    /**********************************************/
    /*  ncconv.c                                  */
    /**********************************************/
    /**
     *  変換モード
     *
     * - 0:初期状態
     * - 1:変換中
     * - 2:全候補中
     * -3:形態素解析中
     */
    NJ_UINT8    njc_mode;

    NJ_UINT16    info_option_id;    /**< iWnn取得情報設定
                                           残り 2bit      : 空きフラグ
                                           下位 1 bit目   : iWnn取得情報モード フラグ
                                           下位 2 bit目   : 候補取得オプション フラグ
                                    */

#define NJ_INFO_OP_MODE_MASK                (NJ_UINT16)0x000f     /**< NJ_CLASS::info_option_id: 取得情報モードマスク */
    /**
     * NJ_CLASS::info_option_id: 取得情報モード 取得
     * @param[in]  id : info_option_id
     * @return          取得情報モード (NJ_INFO_OP_* のいずれか)
     */
#define NJ_GET_INFO_OP_MODE(id) ((id) & NJ_INFO_OP_MODE_MASK)
    /* iWnn取得情報モード定義 */
#define NJ_INFO_OP_MODE_NORMAL              (NJ_UINT16)0x0000     /**< 標準            */
#define NJ_INFO_OP_MODE_MIX                 (NJ_UINT16)0x0001     /**< 交ぜ書き対応    */
#define NJ_INFO_OP_MODE_PARSE               (NJ_UINT16)0x0002     /**< 入力分割対応    */

#define NJ_INFO_OP_SEARCH_SET_MASK          (NJ_UINT16)0x00f0     /**< NJ_CLASS::info_option_id: 候補取得モードマスク */
    /**
     * NJ_CLASS::info_option_id: 候補取得オプション 取得
     * @param[in]  id : info_option_id
     * @return          候補取得オプション (NJ_INFO_OP_SEARCH_SET_* のいずれか)
     */
#define NJ_GET_INFO_OP_SEARCH_SET(id) ((id) & NJ_INFO_OP_SEARCH_SET_MASK)
    /* 候補取得オプション定義 */
#define NJ_INFO_OP_SEARCH_SET_NONE          (NJ_UINT16)0x0000     /**< 設定なし              */
#define NJ_INFO_OP_SEARCH_SET_CAPITALIZE    (NJ_UINT16)0x0010     /**< 大文字小文字セット    */
#define NJ_INFO_OP_SEARCH_SET_PARSE_DIC     (NJ_UINT16)0x0020     /**< 分割用辞書ロード      */

/**< iWnn取得情報設定 デフォルト値定義 */
#define NJ_INFO_OP_DEFAULT    (NJ_INFO_OP_MODE_NORMAL | NJ_INFO_OP_SEARCH_SET_NONE)

    /** 連文節変換処理結果保持領域 */
    NJC_SENTENCE        m_ConvResult;

    /** 変換処理ワーク領域 */
    NJC_CONV        buf_conv;       /**< 連文節変換処理ワーク */
    NJC_CANDIDATE   buf_cand;       /**< 全候補処理結果保持領域 */

    NJC_CANDIDATE_WORK m_cwork;                     /**< 自立語解析用ワーク領域 */
    NJ_CURSOR m_ccur[NJC_MAX_STEM_CANDIDATE];       /**< 辞書検索カーソル */

    /**********************************************/
    /*  ndldic.c                                  */
    /**********************************************/
    /** テンポラリqueue */
    NJ_WQUE que_tmp;

    /**
     * 複合語予測結果保持情報
     *
     */
    NJ_CMPDG_INFO cmpdg_info;

    /**********************************************/
    /*  ndtdic.c                                  */
    /**********************************************/
    /** 学習文字列バッファテンポラリ */
    NJ_CHAR learn_string_tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];
    /** 無変換文字列バッファテンポラリ */
    NJ_CHAR muhenkan_tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];

    /**********************************************/
    /*  neapi.c                                   */
    /**********************************************/
    /** 前確定情報 */
    NJ_PREVIOUS_SELECTION_INFO previous_selection;

    /**
     * 繋がり予測結果保持情報
     *
     */
    NJ_RESULT relation_results[NJ_MAX_RELATION_RESULTS];
    NJ_UINT32 relation_results_count;

    NJ_UINT32 prev_search_range[NJ_MAX_DIC][2];   /**< 繋がりインデックス検索範囲 */
#define NJ_SEARCH_RANGE_TOP     0                 /**< prev_search_range: 検索範囲開始位置 */
#define NJ_SEARCH_RANGE_BOTTOM  1                 /**< prev_search_range: 検索範囲終了位置 */

    /**********************************************/
    /*  nehomo.c                                  */
    /**********************************************/
    /** 重複候補削除用バッファ */
    union {
        NJ_WORK_BUF workbuf;  /** 表記チェック用 */
        NJ_YOMI_BUF yomibuf;  /** 読みチェック用 */
    } h_buf;

    /**********************************************/
    /*  nfapi.c                                   */
    /**********************************************/
    /** 解析環境設定 */
    NJ_ANALYZE_ENV environment;

    /** オプション設定 */
    NJ_OPTION option_data;

    /**
     * 絞込検索対象候補確認フラグ
     *
     * - 0 : 非絞込検索対象候補
     * - 1 : 絞込検索対象候補
     */
    NJ_UINT8 relation_cand_flg;

    /**
     * 各辞書用絞込検索対象候補確認フラグ
     *
     * - 0 : 非絞込検索対象候補
     * - 1 : 絞込検索対象候補
     */
    NJ_UINT8 wk_relation_cand_flg[NJ_MAX_DIC];

    /**********************************************/
    /*  入力補正                                  */
    /**********************************************/
    /** 入力補正作業領域 */
    NJ_CORRECT_CLASS correct_area;

    /**********************************************/
    /*  nj_lib.h                                  */
    /**********************************************/
    NJ_DIC_SET dic_set;         /**< 辞書セット構造体 */
    NJ_DIC_SET tmp_dic_set;     /**< テンポラリ用辞書セット */

    NJ_STATE   state;           /**< 状況適応予測用状況設定 */

    struct {
        /**
         * 学習辞書操作中状態 -登録範囲先頭-
         */
        NJ_UINT16  save_top;
        /**
         * 学習辞書操作中状態 -登録範囲末尾-
         */
        NJ_UINT16  save_bottom;
        /**
         * 学習辞書操作中状態 -登録件数-
         */
        NJ_UINT16  save_count;
        /**
         * 学習辞書操作中状態フラグ
         * - 0 : 非操作中
         * - 1 : 操作中
         */
        NJ_UINT8   commit_status;
    } learndic_status;

    /** 汎用ワーク領域 */
    NJ_CHAR tmp[NJ_MAX_RESULT_LEN + NJ_TERM_LEN];

    /** アンドゥ復旧情報 */
    NJ_UNDO_RESTORE_INFO undo_restore_info;


} NJ_CLASS;

#define NJ_SET_ENV(x,y) ((x).dic_set = (y))


#define NJ_PUT_DIC_KEYWORD(x,y) nj_strcpy(&(x).keyword[0], &(y).dic_set.keyword[0])

#endif /* NJX_LIB_H */
