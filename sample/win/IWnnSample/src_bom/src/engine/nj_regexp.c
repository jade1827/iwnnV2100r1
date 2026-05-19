/**
 * @file
 *   正規表現処理
 *
 *   正規表現パターンのコンパイル、マッチング関数を提供する
 *
 * @author
 *   Copyright(C) OMRON DIGITAL Co., Ltd. 2022-2025 All Rights Reserved.
 */
/************************************************/
/*           インクルードファイル               */
/************************************************/
#include "nj_lib.h"
#include "nj_dicif.h"
#include "nj_ext.h"
#include "nj_err.h"

/************************************************/
/*              define  宣  言                  */
/************************************************/
/* トークン定義 */
#define NJ_REG_TOKEN_CHAR              (NJ_UINT8)1     /* 文字 */
#define NJ_REG_TOKEN_CHAR_SURROGATE    (NJ_UINT8)2     /* サロゲートペア文字 */
#define NJ_REG_TOKEN_ESCAPE            (NJ_UINT8)3     /* '\' */
#define NJ_REG_TOKEN_DOT               (NJ_UINT8)4     /* '.' */
#define NJ_REG_TOKEN_UNION             (NJ_UINT8)5     /* '|' */
#define NJ_REG_TOKEN_LPAR              (NJ_UINT8)6     /* '(' */
#define NJ_REG_TOKEN_RPAR              (NJ_UINT8)7     /* ')' */
#define NJ_REG_TOKEN_LSQUA             (NJ_UINT8)8     /* '[' */
#define NJ_REG_TOKEN_RSQUA             (NJ_UINT8)9     /* ']' */
#define NJ_REG_TOKEN_HYPH              (NJ_UINT8)10    /* '-' */
#define NJ_REG_TOKEN_STAR              (NJ_UINT8)11    /* '*' */
#define NJ_REG_TOKEN_PLUS              (NJ_UINT8)12    /* '+' */
#define NJ_REG_TOKEN_QUEST             (NJ_UINT8)13    /* '?' */
#define NJ_REG_TOKEN_END               (NJ_UINT8)0     /* 文字列の終わり */

/* 構文定義 */
#define NJ_REG_OPERATION_CHAR          (NJ_UINT8)1    /* 文字 */
#define NJ_REG_OPERATION_ANY           (NJ_UINT8)2    /* 任意の1文字 */
#define NJ_REG_OPERATION_RANGE         (NJ_UINT8)3    /* [X-Y] */
#define NJ_REG_OPERATION_CONCAT        (NJ_UINT8)4    /* XY */
#define NJ_REG_OPERATION_UNION         (NJ_UINT8)5    /* X|Y */
#define NJ_REG_OPERATION_CLOSURE       (NJ_UINT8)6    /* X* */
#define NJ_REG_OPERATION_EMPTY         (NJ_UINT8)0    /* 空 */

/* NFAの開始状態 */
#define NJ_REG_NFA_ENTRY    0
/* NFAの終了状態 */
#define NJ_REG_NFA_EXIT     1

/* ε遷移 */
#define NJ_REG_TRANSITION_EMPTY    (NJ_CHAR)(0xFFFF)

/* 任意の1文字による遷移(.) */
#define NJ_REG_TRANSITION_ANY      (NJ_CHAR)0x0000

/* 特殊文字 文字コード定義 */
#define NJ_REG_CHAR_DOLLER           (NJ_CHAR)0x2400    /* '$' */
#define NJ_REG_CHAR_L_PARENTHESIS    (NJ_CHAR)0x2800    /* '(' */
#define NJ_REG_CHAR_R_PARENTHESIS    (NJ_CHAR)0x2900    /* ')' */
#define NJ_REG_CHAR_ASTERISK         (NJ_CHAR)0x2A00    /* '*' */
#define NJ_REG_CHAR_PLUS             (NJ_CHAR)0x2B00    /* '+' */
#define NJ_REG_CHAR_HYPHEN           (NJ_CHAR)0x2D00    /* '-' */
#define NJ_REG_CHAR_DOT              (NJ_CHAR)0x2E00    /* '.' */
#define NJ_REG_CHAR_QUESTION         (NJ_CHAR)0x3F00    /* '?' */
#define NJ_REG_CHAR_L_BRACKET        (NJ_CHAR)0x5B00    /* '[' */
#define NJ_REG_CHAR_REV_SLANT        (NJ_CHAR)0x5C00    /* '\' */
#define NJ_REG_CHAR_R_BRACKET        (NJ_CHAR)0x5D00    /* ']' */
#define NJ_REG_CHAR_CIRCUMFLEX       (NJ_CHAR)0x5E00    /* '^' */
#define NJ_REG_CHAR_VERTICAL_LINE    (NJ_CHAR)0x7C00    /* '|' */

/* 後続処理タイプ
   <expression>,<term>,<factor>,<primary>の説明は関数parse_pattern()参照 */
/* <expression> */
#define NJ_REG_PARSE_STACK_TYPE_EXPR1    1
#define NJ_REG_PARSE_STACK_TYPE_EXPR2    2
#define NJ_REG_PARSE_STACK_TYPE_EXPR3    3
/* <term> */
#define NJ_REG_PARSE_STACK_TYPE_TERM1    4
#define NJ_REG_PARSE_STACK_TYPE_TERM2    5
#define NJ_REG_PARSE_STACK_TYPE_TERM3    6
/* <factor> (<primary>の解析を含む) */
#define NJ_REG_PARSE_STACK_TYPE_FACT1    7
#define NJ_REG_PARSE_STACK_TYPE_FACT2    8
#define NJ_REG_PARSE_STACK_TYPE_FACT3    9

/* アンカーフラグの値設定 */
#define NJ_REG_SET_ANCHOR_HEAD(flag)    ((flag) |= (NJ_UINT8)0x10)
#define NJ_REG_SET_ANCHOR_END(flag)     ((flag) |= (NJ_UINT8)0x01)
/* アンカーフラグの値取得 */
#define NJ_REG_GET_ANCHOR_HEAD(flag)    ((flag) & (NJ_UINT8)0x10)
#define NJ_REG_GET_ANCHOR_END(flag)     ((flag) & (NJ_UINT8)0x01)

/* エンディアンの反転 */
#define NJ_REG_INVERT_ENDIAN(c)    (((NJ_CHAR)((c) & 0x00FF) << 8) + ((c) >> 8))

/************************************************/
/*              prototype  宣  言               */
/************************************************/
NJ_VOID check_anchor(NJ_REGEXP *regexp);
NJ_UINT8 get_char_token(NJ_CHAR *c);
NJ_VOID store_fixed_string(NJ_REGEXP *regexp);
NJ_VOID get_token(NJ_REGEXP *regexp);
NJ_INT16 make_tree_node(NJ_REGEXP *regexp, NJ_UINT8 operation, NJ_INT16 left, NJ_INT16 right);
NJ_INT16 make_atom(NJ_REGEXP *regexp, NJ_CHAR *c);
NJ_INT16 make_atom_any(NJ_REGEXP *regexp);
NJ_INT16 make_atom_range(NJ_REGEXP *regexp, NJ_CHAR lower, NJ_CHAR upper);
NJ_VOID parse_push(NJ_REG_PARSE_STACK* stack, NJ_UINT8 type, NJ_INT16 index);
NJ_REG_PARSE_STACK_INFO *parse_pop(NJ_REG_PARSE_STACK* stack);
NJ_INT16 parse_pattern(NJ_REGEXP *regexp);
NJ_INT16 resolve_square(NJ_REGEXP *regexp);
NJ_INT16 build_syntax_tree(NJ_REGEXP *regexp);
NJ_INT16 generate_nstate(NJ_REGEXP *regexp);
NJ_INT16 add_nfa_transition(NJ_REGEXP *regexp, NJ_INT16 from, NJ_INT16 to, NJ_CHAR *c);
NJ_VOID nfa_push(NJ_REG_NFA_STACK* stack, NJ_UINT8 operation, NJ_INT16 index, NJ_INT16 state1, NJ_INT16 state2, NJ_INT16 entry, NJ_INT16 way_out);
NJ_REG_NFA_STACK_INFO *nfa_pop(NJ_REG_NFA_STACK* stack);
NJ_INT16 generate_nfa(NJ_REGEXP *regexp, NJ_INT16 index, NJ_INT16 entry, NJ_INT16 way_out);
NJ_INT16 build_nfa(NJ_REGEXP *regexp, NJ_INT16 top_index);
NJ_UINT8 is_nstate_included(NJ_REG_NSTATE_SET *state, NJ_INT16 s);
NJ_VOID add_nstate_to_state_set(NJ_REG_NSTATE_SET *state, NJ_INT16 s);
NJ_VOID merge_nstate_set(NJ_REG_NSTATE_SET *dest, NJ_REG_NSTATE_SET *src);
NJ_VOID mark_empty_transition(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *state, NJ_INT16 s);
NJ_VOID collect_empty_transition(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *state);
NJ_UINT8 compare_nstate(NJ_REG_NSTATE_SET *a, NJ_REG_NSTATE_SET *b);
NJ_INT16 regist_dstate(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *s);
NJ_REG_DSTATE *fetch_unvisited_dstate(NJ_REGEXP *regexp);
NJ_INT16 compute_reachable_nstate(NJ_REGEXP *regexp, NJ_REG_DSTATE *dstate);
NJ_INT16 convert_nfa_to_dfa(NJ_REGEXP *regexp);
NJ_INT16 string_search(NJ_CHAR *str, NJ_CHAR* target);
NJ_REG_DSTATE *next_dstate(NJ_REGEXP *regexp, NJ_REG_DSTATE *state, NJ_CHAR *c);
NJ_INT16 next_dstate_on_the_fly(NJ_REGEXP *regexp, NJ_REG_DSTATE *dstate_from, NJ_REG_DSTATE *dstate_to, NJ_CHAR *c);

/************************************************/
/*        パターンコンパイル 内部処理           */
/************************************************/
/**
 * アンカーが含まれているか確認する
 * current_pattern_posが初期化されている前提
 *
 * @param[in, out] *regexp 正規表現処理構造体
 */
NJ_VOID check_anchor(NJ_REGEXP *regexp) {
    NJ_UINT16 len;    /* パターン文字列の長さ */

    len = nj_strlen(regexp->input_pattern);
    if (len <= 0) {
        return;
    }

    /* 先頭のアンカー'^' */
    if (regexp->input_pattern[0] == NJ_REG_CHAR_CIRCUMFLEX) {
        NJ_REG_SET_ANCHOR_HEAD(regexp->anchor_flag);
        regexp->tree.current_pattern_pos++;
    }

    /* 末尾のアンカー'$' */
    if (regexp->input_pattern[len - 1] == NJ_REG_CHAR_DOLLER) {
        /* $が\でエスケープされていないか確認 */
        if ((len <= 1) || (regexp->input_pattern[len - 2] != NJ_REG_CHAR_REV_SLANT)) {
            NJ_REG_SET_ANCHOR_END(regexp->anchor_flag);
            /* 末尾のアンカーは取り除いておく */
            regexp->input_pattern[len - 1] = NJ_CHAR_NUL;
        }
    }
    return;
}

/**
 * パターン内文字のトークンを取得する
 * エスケープの場合の文字を見るため引数はポインタとする
 *
 * @param[in] *c パターン内の文字
 *
 * @retval トークン
 */
NJ_UINT8 get_char_token(NJ_CHAR *c) {
    NJ_UINT8 ret_token;    /* トークン */

    switch (*c) {
    case NJ_CHAR_NUL:
        ret_token = NJ_REG_TOKEN_END;
        break;
    case NJ_REG_CHAR_REV_SLANT:
        if (*(c + 1) == NJ_CHAR_NUL) {
            /* 次に文字がないためENDとして扱う */
            ret_token = NJ_REG_TOKEN_END;
        } else {
            /* ESCAPEを返すときは次に文字があることを保証する */
            ret_token = NJ_REG_TOKEN_ESCAPE;
        }
        break;
    case NJ_REG_CHAR_DOT:
        ret_token = NJ_REG_TOKEN_DOT;
        break;
    case NJ_REG_CHAR_VERTICAL_LINE:
        ret_token = NJ_REG_TOKEN_UNION;
        break;
    case NJ_REG_CHAR_L_PARENTHESIS:
        ret_token = NJ_REG_TOKEN_LPAR;
        break;
    case NJ_REG_CHAR_R_PARENTHESIS:
        ret_token = NJ_REG_TOKEN_RPAR;
        break;
    case NJ_REG_CHAR_L_BRACKET:
        ret_token = NJ_REG_TOKEN_LSQUA;
        break;
    case NJ_REG_CHAR_R_BRACKET:
        ret_token = NJ_REG_TOKEN_RSQUA;
        break;
    case NJ_REG_CHAR_HYPHEN:
        ret_token = NJ_REG_TOKEN_HYPH;
        break;
    case NJ_REG_CHAR_ASTERISK:
        ret_token = NJ_REG_TOKEN_STAR;
        break;
    case NJ_REG_CHAR_PLUS:
        ret_token = NJ_REG_TOKEN_PLUS;
        break;
    case NJ_REG_CHAR_QUESTION:
        ret_token = NJ_REG_TOKEN_QUEST;
        break;
    default:
        if (NJ_CHAR_LEN(c) > 1) {
            /* サロゲートペア文字 */
            ret_token = NJ_REG_TOKEN_CHAR_SURROGATE;
        } else {
            ret_token = NJ_REG_TOKEN_CHAR;
        }
        break;
    }

    return ret_token;
}

/**
 * 先頭の固定文字列を保存する
 * check_anchor実行済みの前提
 *
 * @param[in, out] *regexp 正規表現処理構造体
 */
NJ_VOID store_fixed_string(NJ_REGEXP *regexp) {
    NJ_CHAR *str = regexp->tree.current_pattern_pos;
                                        /* 確認中の文字ポインタ */
    NJ_UINT16 len = 0;                  /* 固定文字列長 */
    NJ_UINT16 previous_char_len = 0;    /* 直前に見つけた文字長 */
    NJ_UINT8 current_token;             /* 確認中のトークン */
    NJ_UINT8 end_flag = 0;              /* 解析終了フラグ */

    /* 初期化 */
    regexp->fixed_string[0] = NJ_CHAR_NUL;

    while ((current_token = get_char_token(str)) != NJ_REG_TOKEN_END) {
        if (len >= NJ_REG_MAX_PATTERN_LEN) {
            return; /*NCH*/
        }

        switch (current_token) {
        case NJ_REG_TOKEN_CHAR:
        case NJ_REG_TOKEN_HYPH:
            regexp->fixed_string[len] = *str;
            len++;
            previous_char_len = 1;
            break;
        case NJ_REG_TOKEN_CHAR_SURROGATE:
            regexp->fixed_string[len] = *str;
            len++;
            str++;
            if (len >= NJ_REG_MAX_PATTERN_LEN) {
                end_flag = 1; /*NCH*/
                break; /*NCH*/
            }
            regexp->fixed_string[len] = *str;
            len++;
            previous_char_len = 2;
            break;
        case NJ_REG_TOKEN_ESCAPE:
            /* エスケープのため次の文字を読み込む */
            str++;
            regexp->fixed_string[len] = *str;
            len++;
            previous_char_len = 1;
            break;
        case NJ_REG_TOKEN_DOT:
        case NJ_REG_TOKEN_LPAR:
        case NJ_REG_TOKEN_LSQUA:
            /* 直前の文字までを固定文字列として扱う */
            regexp->tree.current_pattern_pos = str;
            end_flag = 1;
            break;
        case NJ_REG_TOKEN_STAR:
        case NJ_REG_TOKEN_PLUS:
        case NJ_REG_TOKEN_QUEST:
            /* 2文字前までを固定文字列として扱う */
            if (len >= previous_char_len) {
                regexp->fixed_string[len - previous_char_len] = NJ_CHAR_NUL;
                regexp->tree.current_pattern_pos = (str - previous_char_len);
            }
            end_flag = 1;
            break;
        default:
            /* 固定文字列なしとする */
            regexp->fixed_string[0] = NJ_CHAR_NUL;
            end_flag = 1;
            break;
        }

        if (end_flag != 0) {
            return;
        }

        str++;
    }

    /* ここに到達するのはパターン文字列がすべて固定文字列の場合 */
    regexp->tree.current_pattern_pos = str;
    return;
}

/**
 * トークンを1つ読み込む
 *
 * @param[in, out] *regexp 正規表現処理構造体
 */
NJ_VOID get_token(NJ_REGEXP *regexp) {
    NJ_CHAR tk_char[NJ_REG_CHAR_SIZE];    /* 文字 */
    NJ_UINT8 current_token;               /* 確認中のトークン */

    /* 初期化 */
    tk_char[0] = NJ_CHAR_NUL;

    /* 文字をトークンに変換する */
    current_token = get_char_token(regexp->tree.current_pattern_pos);
    if (current_token != NJ_REG_TOKEN_END) {
        if (current_token == NJ_REG_TOKEN_ESCAPE) {
            /* エスケープ文字のため、次の文字をCHARとして扱う */
            regexp->tree.current_pattern_pos++;
            current_token = get_char_token(regexp->tree.current_pattern_pos);
            if (current_token != NJ_REG_TOKEN_END) {
                if (current_token == NJ_REG_TOKEN_CHAR_SURROGATE) {
                    tk_char[0] = *regexp->tree.current_pattern_pos;
                    regexp->tree.current_pattern_pos++;
                    tk_char[1] = *regexp->tree.current_pattern_pos;
                } else {
                    current_token = NJ_REG_TOKEN_CHAR;
                    tk_char[0] = *regexp->tree.current_pattern_pos;
                    tk_char[1] = NJ_CHAR_NUL;
                }
            }
        } else if (current_token == NJ_REG_TOKEN_CHAR_SURROGATE) {
            tk_char[0] = *regexp->tree.current_pattern_pos;
            regexp->tree.current_pattern_pos++;
            tk_char[1] = *regexp->tree.current_pattern_pos;
        } else {
            /* []内では特殊文字も通常文字として扱うため、
              トークンに関わらず、文字は保持しておく */
            tk_char[0] = *regexp->tree.current_pattern_pos;
            tk_char[1] = NJ_CHAR_NUL;
        }

        if (current_token != NJ_REG_TOKEN_END) {
            regexp->tree.current_pattern_pos++;
        }
    }

    regexp->tree.current_token = current_token;
    nj_strncpy(regexp->tree.token_char, tk_char, NJ_REG_CHAR_SIZE);
    return;
}

/**
 * 構文木のノードを作成する
 *
 * @param[in, out] *regexp   正規表現処理構造体
 * @param[in]      operation ノードが表す演算
 * @param[in]      left      左の子ノード
 * @param[in]      right     右の子ノード
 *
 * @retval 作成したノードのインデックス
 */
NJ_INT16 make_tree_node(NJ_REGEXP *regexp, NJ_UINT8 operation, NJ_INT16 left, NJ_INT16 right) {
    NJ_REG_TREE_NODE *node;    /* 作成するノード */

    /* ノード最大数チェック */
    if (regexp->tree.node_count >= NJ_REG_MAX_NODE_NUM) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NODE_NUM_OVER);
    }

    /* ノードを割り当てる */
    node = &(regexp->tree.node[regexp->tree.node_count]);
    regexp->tree.node_count++;

    /* ノードに情報を設定する */
    node->operation = operation;
    node->info.children.left = left;
    node->info.children.right = right;

    return (NJ_INT16)(regexp->tree.node_count - 1);
}

/**
 * 構文木の葉を作成する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      *c      葉が表す文字
 *
 * @retval 作成した葉のインデックス
 */
NJ_INT16 make_atom(NJ_REGEXP *regexp, NJ_CHAR *c) {
    NJ_REG_TREE_NODE *node;    /* 作成する葉 */

    /* ノード最大数チェック */
    if (regexp->tree.node_count >= NJ_REG_MAX_NODE_NUM) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NODE_NUM_OVER);
    }

    /* 葉を割り当てる */
    node = &(regexp->tree.node[regexp->tree.node_count]);
    regexp->tree.node_count++;

    /* 葉に情報を設定する */
    node->operation = NJ_REG_OPERATION_CHAR;
    nj_strncpy(node->info.c, c, NJ_REG_CHAR_SIZE);

    return (NJ_INT16)(regexp->tree.node_count - 1);
}

/**
 * 構文木の葉(任意の1文字.)を作成する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval 作成した葉のインデックス
 */
NJ_INT16 make_atom_any(NJ_REGEXP *regexp) {
    NJ_REG_TREE_NODE *node;    /* 作成する葉 */

    /* ノード最大数チェック */
    if (regexp->tree.node_count >= NJ_REG_MAX_NODE_NUM) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NODE_NUM_OVER);
    }

    /* 葉を割り当てる */
    node = &(regexp->tree.node[regexp->tree.node_count]);
    regexp->tree.node_count++;

    /* 葉に情報を設定する */
    node->operation = NJ_REG_OPERATION_ANY;
    node->info.c[0] = NJ_CHAR_NUL;

    return (NJ_INT16)(regexp->tree.node_count - 1);
}

/**
 * 構文木の葉(範囲指定)を作成する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      lower   葉が表す範囲下限
 * @param[in]      upper   葉が表す範囲上限
 *
 * @retval 作成した葉のインデックス
 */
NJ_INT16 make_atom_range(NJ_REGEXP *regexp, NJ_CHAR lower, NJ_CHAR upper) {
    NJ_REG_TREE_NODE *node;    /* 作成する葉 */

    /* ノード最大数チェック */
    if (regexp->tree.node_count >= NJ_REG_MAX_NODE_NUM) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NODE_NUM_OVER);
    }

    /* 葉を割り当てる */
    node = &(regexp->tree.node[regexp->tree.node_count]);
    regexp->tree.node_count++;

    /* 葉に情報を設定する */
    node->operation = NJ_REG_OPERATION_RANGE;
    node->info.range.lower = lower;
    node->info.range.upper = upper;

    return (NJ_INT16)(regexp->tree.node_count - 1);
}

/**
 * 構文木生成処理のスタックをpushする
 *
 * @param[in, out] *stack スタック情報
 * @param[in]      type   保存情報type
 * @param[in]      index  保存情報index
 */
NJ_VOID parse_push(NJ_REG_PARSE_STACK* stack, NJ_UINT8 type, NJ_INT16 index) {
    NJ_REG_PARSE_STACK_INFO *info;    /* スタックに追加する内容 */

    if (stack->stack_num >= NJ_REG_PARSE_STACK_SIZE) {
        return; /*NCH*/
    }
    info = &(stack->elements[stack->stack_num]);
    stack->stack_num++;
    info->type = type;
    info->index = index;
    return;
}

/**
 * 構文木生成処理のスタックをpopする
 *
 * @param[in, out] *stack スタック情報
 *
 * @retval popした処理情報
 */
NJ_REG_PARSE_STACK_INFO *parse_pop(NJ_REG_PARSE_STACK* stack) {
    if (stack->stack_num <= 0) {
        return NULL; /*NCH*/
    }
    return &(stack->elements[--stack->stack_num]);
}

/**
 * 構文木生成内部処理
 *
 * 正規表現を再帰下降構文解析によって、構文木の形にする
 * ただし、関数の再帰呼び出しを回避するため、スタックに積みながら
 * 各構文を順に処理する
 *
 * 構文木を生成する構文規則は以下のとおり
 *  式   <expression> ::= <term> | <term> "|" <expression>
 *  項   <term>       ::= 項なし | <factor> <term>
 *  因子 <factor>     ::= <primary> | <primary> "*" | <primary> "+" | <primary> "?"
 *  優先 <primary>    ::= Character | "(" <expression> ")" | "[" 文字クラス "]"
 * ただし、<primary>はコーディングの都合上<factor>に含める
 * 文字クラスの解析はresolve_square()で行う
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval  <0 エラー
 * @retval >=0 構文木の頂点
 */
NJ_INT16 parse_pattern(NJ_REGEXP *regexp) {
    NJ_REG_PARSE_STACK *stack = &(regexp->work.parse_stack);
                                      /* スタック情報 */
    NJ_REG_PARSE_STACK_INFO *info;    /* スタックの内容 */
    NJ_INT16 node_index = 0;          /* ノードのインデックス */

    /* 最初のスタックを積む */
    stack->stack_num = 0;
    parse_push(stack, NJ_REG_PARSE_STACK_TYPE_EXPR1, 0);

    while (stack->stack_num > 0) {
        info = parse_pop(stack);

        switch (info->type) {
        case NJ_REG_PARSE_STACK_TYPE_EXPR1:
            /* 選択の解析1
               <expression>の後続処理と<term>を積む */
            parse_push(stack, NJ_REG_PARSE_STACK_TYPE_EXPR2, 0);
            parse_push(stack, NJ_REG_PARSE_STACK_TYPE_TERM1, 0);
            break;

        case NJ_REG_PARSE_STACK_TYPE_EXPR2:
            /* 選択の解析2
               選択を表す'|'が存在する場合は<expression>の後続処理と<term>を積む */
            if (regexp->tree.current_token == NJ_REG_TOKEN_UNION) {
                get_token(regexp);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_EXPR3, node_index);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_TERM1, 0);
            }
            break;

        case NJ_REG_PARSE_STACK_TYPE_EXPR3:
            /* 選択の解析3
               選択のノードを生成し、'|'が存在する限り解析を続けるため、
               選択の解析2を積む */
            node_index = make_tree_node(regexp, NJ_REG_OPERATION_UNION, info->index, node_index);
            parse_push(stack, NJ_REG_PARSE_STACK_TYPE_EXPR2, node_index);
            break;

        case NJ_REG_PARSE_STACK_TYPE_TERM1:
            /* 連結の解析1 */
            switch (regexp->tree.current_token) {
            case NJ_REG_TOKEN_UNION:
            case NJ_REG_TOKEN_RPAR:
            case NJ_REG_TOKEN_END:
                /* '|',')',ENDの場合は連結がないためEMPTYのノードを生成する */
                node_index = make_tree_node(regexp, NJ_REG_OPERATION_EMPTY, -1, -1);
                break;
            default:
                /* その他の場合は<term>の後続処理と<fact>を積む */
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_TERM2, 0);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT1, 0);
                break;
            }
            break;

        case NJ_REG_PARSE_STACK_TYPE_TERM2:
            /* 連結の解析2
               '|',')',END以外の場合は<term>の後続処理と<fact>を積む */
            if ((regexp->tree.current_token != NJ_REG_TOKEN_UNION) &&
                (regexp->tree.current_token != NJ_REG_TOKEN_RPAR) &&
                (regexp->tree.current_token != NJ_REG_TOKEN_END)) {
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_TERM3, node_index);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT1, 0);
            }
            break;

        case NJ_REG_PARSE_STACK_TYPE_TERM3:
            /* 連結の解析3
               連結のノードを生成し、連結が存在する限り解析を続けるため、
               連結の解析2を積む */
            node_index = make_tree_node(regexp, NJ_REG_OPERATION_CONCAT, info->index, node_index);
            parse_push(stack, NJ_REG_PARSE_STACK_TYPE_TERM2, node_index);
            break;

        case NJ_REG_PARSE_STACK_TYPE_FACT1:
            /* 繰り返し、優先の解析1
               繰り返しの解析はFACT2で行うこととし、ここでは<primary>の解析を先に行う */
            switch (regexp->tree.current_token) {
            case NJ_REG_TOKEN_CHAR:
            case NJ_REG_TOKEN_CHAR_SURROGATE:
            case NJ_REG_TOKEN_HYPH:
                /* 文字そのものの場合、葉を生成して<fact>の後続処理を積む */
                node_index = make_atom(regexp, regexp->tree.token_char);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT2, 0);
                get_token(regexp);
                break;
            case NJ_REG_TOKEN_DOT:
                /* '.'の場合、ANYの葉を生成して<fact>の後続処理を積む */
                node_index = make_atom_any(regexp);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT2, 0);
                get_token(regexp);
                break;
            case NJ_REG_TOKEN_LPAR:
                /* '('の場合、<fact>の後続処理と
                   括弧内の正規表現解析のため<expression>を積む */
                get_token(regexp);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT2, 0);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT3, 0);
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_EXPR1, 0);
                break;
            case NJ_REG_TOKEN_LSQUA:
                /* '['の場合、文字クラスの解析を行う */
                get_token(regexp);
                node_index = resolve_square(regexp);
                if (regexp->tree.current_token != NJ_REG_TOKEN_RSQUA) {
                    /* 閉じ括弧がないためエラー */
                    return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
                }
                /* 文字クラスの解析後を<fact>の後続処理を積む */
                parse_push(stack, NJ_REG_PARSE_STACK_TYPE_FACT2, 0);
                get_token(regexp);
                break;
            default:
                node_index = NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
                break;
            }
            break;

        case NJ_REG_PARSE_STACK_TYPE_FACT2:
            /* 繰り返し、優先の解析2
               '*','+','?'の場合、各繰り返しに応じたノードを生成する */
            switch (regexp->tree.current_token) {
            case NJ_REG_TOKEN_STAR:
                node_index = make_tree_node(regexp, NJ_REG_OPERATION_CLOSURE, node_index, -1);
                if (node_index < 0) {
                    return node_index;
                }
                get_token(regexp);
                break;
            case NJ_REG_TOKEN_PLUS:
                node_index = make_tree_node(regexp, NJ_REG_OPERATION_CONCAT, node_index, make_tree_node(regexp, NJ_REG_OPERATION_CLOSURE, node_index, -1));
                if (node_index < 0) {
                    return node_index;
                }
                get_token(regexp);
                break;
            case NJ_REG_TOKEN_QUEST:
                node_index = make_tree_node(regexp, NJ_REG_OPERATION_UNION, make_tree_node(regexp, NJ_REG_OPERATION_EMPTY, -1, -1), node_index);
                if (node_index < 0) {
                    return node_index;
                }
                get_token(regexp);
                break;
            default:
                /* その他のトークンは何もしない */
                break;
            }
            break;

        case NJ_REG_PARSE_STACK_TYPE_FACT3:
        default:
            /* 繰り返し、優先の解析3
               <primary>の"()"内部の解析後、')'が出現しない場合は構文エラーとする */
            if (regexp->tree.current_token != NJ_REG_TOKEN_RPAR) {
                /* 閉じ括弧がないためエラー */
                return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
            }
            get_token(regexp);
            break;
        }

        if (node_index < 0) {
            /* エラー */
            return node_index;
        }
    }

    return node_index;
}

/**
 * []内の構文木生成処理
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval  <0 エラー
 * @retval >=0 []内の構文木の頂点
 */
NJ_INT16 resolve_square(NJ_REGEXP *regexp) {
    NJ_INT16 node_index;         /* ノードのインデックス */
    NJ_INT16 temp_index = -1;    /* ノードのインデックス一時保持用 */
    NJ_INT16 square_top = -1;    /* []内の構文木先頭 */
    NJ_CHAR previous_char[NJ_REG_CHAR_SIZE];
                                 /* 直前に解析した文字 */
    NJ_CHAR temp_char[NJ_REG_CHAR_SIZE];
                                 /* 登録文字バッファ */

    while (regexp->tree.current_token != NJ_REG_TOKEN_END) {
        if (regexp->tree.current_token == NJ_REG_TOKEN_RSQUA) {
            break;
        }

        /* 次にくる文字によって、ノードの種類が変わるため、
           2つの文字を保持して処理する */
        nj_strncpy(previous_char, regexp->tree.token_char, NJ_REG_CHAR_SIZE);
        get_token(regexp);

        if (regexp->tree.current_token == NJ_REG_TOKEN_RSQUA) {
            node_index = make_atom(regexp, previous_char);
            if (temp_index >= 0) {
                regexp->tree.node[temp_index].info.children.right = node_index;
            } else {
                square_top = node_index;
            }
            break;
        } else if (regexp->tree.current_token == NJ_REG_TOKEN_HYPH) {
            /* 範囲指定か'-'そのものかの判断のため、さらに次の文字を確認 */
            get_token(regexp);
            if (regexp->tree.current_token == NJ_REG_TOKEN_RSQUA) {
                /* 末尾の'-'のため通常文字として扱う */
                node_index = make_atom(regexp, previous_char);
                temp_char[0] = NJ_REG_CHAR_HYPHEN;
                temp_char[1] = NJ_CHAR_NUL;
                node_index = make_tree_node(regexp, NJ_REG_OPERATION_UNION, node_index, make_atom(regexp, temp_char));
                if (temp_index >= 0) {
                    regexp->tree.node[temp_index].info.children.right = node_index;
                } else {
                    square_top = node_index;
                }
                break;
            } else {
                /* 範囲指定 */
                if ((previous_char[1] != NJ_CHAR_NUL) || (regexp->tree.token_char[1] != NJ_CHAR_NUL)) {
                    /* 範囲指定にサロゲートペア文字が指定された */
                    return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
                }

                node_index = make_atom_range(regexp, previous_char[0], regexp->tree.token_char[0]);
                /* 葉で終わるかノードでつなぐか判定 */
                get_token(regexp);
                if (regexp->tree.current_token == NJ_REG_TOKEN_RSQUA) {
                    /* 続きがないため葉 */
                    if (temp_index >= 0) {
                        regexp->tree.node[temp_index].info.children.right = node_index;
                    } else {
                        square_top = node_index;
                    }
                    break;
                } else {
                    /* 続きがないためunionノード */
                    node_index = make_tree_node(regexp, NJ_REG_OPERATION_UNION, node_index, -1);
                    if (square_top < 0) {
                        /* []のツリー先頭を返すために覚えておく */
                        square_top = node_index;
                    }
                    if (temp_index >= 0) {
                        regexp->tree.node[temp_index].info.children.right = node_index;
                    }
                    temp_index = node_index;
                }
            }
        } else {
            /* []内は特殊文字もエスケープ不要で通常文字として扱う */
            /* 生成するノードの右側は未知のためNULL指定、後でポインタが入る */
            node_index = make_tree_node(regexp, NJ_REG_OPERATION_UNION, make_atom(regexp, previous_char), -1);
            if (square_top < 0) {
                /* []のツリー先頭を返すために覚えておく */
                square_top = node_index;
            }
            if (temp_index >= 0) {
                regexp->tree.node[temp_index].info.children.right = node_index;
            }
            temp_index = node_index;
        }
    }

    if (square_top < 0) {
        /* 構文エラー */
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
    }

    return square_top;
}

/**
 * 正規表現パターンから構文木を生成する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval  <0 エラー
 * @retval >=0 構文木の頂点
 */
NJ_INT16 build_syntax_tree(NJ_REGEXP *regexp) {
    NJ_INT16 ret;    /* 戻り値 */

    /* 初期化 */
    regexp->tree.node_count = 0;

    /* パースのため先頭を読み込んでおく */
    get_token(regexp);

    /* 正規表現をパースする */
    ret = parse_pattern(regexp);
    if (ret < 0) {
        return ret;
    }

    /* 次のトークンがENDでなければエラー */
    if (regexp->tree.current_token != NJ_REG_TOKEN_END) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_ILLEGAL_SYNTAX);
    }

    /* 構文木の頂点を保存しておく */
    regexp->tree.tree_top = ret;

    /* 生成した構文木の頂点ノードインデックスを返す */
    return ret;
}


/**
 * NFA状態に番号を割り当てる
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval  <0 エラー
 * @retval >=0 NFA状態の番号
 */
NJ_INT16 generate_nstate(NJ_REGEXP *regexp) {
    /* NFAの状態数の上限をチェックする */
    if (regexp->nfa.nstate_num >= NJ_REG_MAX_NSTATE) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NSTATE_NUM_OVER);
    }
    regexp->nfa.nstate_num++;
    return (NJ_INT16)(regexp->nfa.nstate_num - 1);
}

/**
 * NFAに状態遷移を追加する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      from    遷移元
 * @param[in]      to      遷移先
 * @param[in]      *c      遷移する文字
 *
 * @retval <0 エラー
 * @retval  0 追加成功
 */
NJ_INT16 add_nfa_transition(NJ_REGEXP *regexp, NJ_INT16 from, NJ_INT16 to, NJ_CHAR *c) {
    NJ_REG_NFA *nfa = &(regexp->nfa);         /* NFAの格納領域 */
    NJ_REG_NFA_TRANSITION *nfa_transition;    /* NFA状態遷移の格納領域 */

    /* 状態遷移数の上限をチェックする */
    if (nfa->nfa_transition_count >= NJ_REG_MAX_NFA_TRANSITION) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NFA_TRANSITION_NUM_OVER);
    }

    nfa_transition = &(nfa->nfa_transition[nfa->nfa_transition_count]);
    nfa->nfa_transition_count++;

    nj_strncpy(nfa_transition->c, c, NJ_REG_CHAR_SIZE);
    nfa_transition->to = to;
    nfa_transition->next_index = nfa->nstate[from];
    nfa->nstate[from] = (NJ_INT16)(nfa->nfa_transition_count - 1);

    return 0;
}

/**
 * NFA生成処理のスタックをpushする
 *
 * @param[in, out] *stack    スタック情報
 * @param[in]      operation 保存情報operation
 * @param[in]      index     保存情報index
 * @param[in]      state1    保存情報state1
 * @param[in]      state2    保存情報state2
 * @param[in]      entry     保存情報entry
 * @param[in]      way_out   保存情報way_out
 */
NJ_VOID nfa_push(NJ_REG_NFA_STACK* stack, NJ_UINT8 operation, NJ_INT16 index, NJ_INT16 state1, NJ_INT16 state2, NJ_INT16 entry, NJ_INT16 way_out) {
    NJ_REG_NFA_STACK_INFO *info;    /* スタックの内容 */

    if (stack->stack_num >= NJ_REG_NFA_STACK_SIZE) {
        return; /*NCH*/
    }
    info = &(stack->elements[stack->stack_num]);
    stack->stack_num++;
    info->operation = operation;
    info->index = index;
    info->state1 = state1;
    info->state2 = state2;
    info->entry = entry;
    info->way_out = way_out;
    return;
}

/**
 * NFA生成処理のスタックをpopする
 *
 * @param[in, out] *stack スタック情報
 *
 * @retval popした処理情報
 */
NJ_REG_NFA_STACK_INFO *nfa_pop(NJ_REG_NFA_STACK* stack) {
    if (stack->stack_num <= 0) {
        return NULL;
    }
    return &(stack->elements[--stack->stack_num]);
}

/**
 * NFA生成内部処理
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      index   構文木の頂点インデックス
 * @param[in]      entry   遷移の入口
 * @param[in]      way_out 遷移の出口
 *
 * @retval <0 エラー

 * @retval  0 生成成功
 */
NJ_INT16 generate_nfa(NJ_REGEXP *regexp, NJ_INT16 index, NJ_INT16 entry, NJ_INT16 way_out) {
    NJ_REG_NFA_STACK *stack = &(regexp->work.nfa_stack);
                                            /* スタック情報 */
    NJ_REG_NFA_STACK_INFO *info;            /* スタックの内容 */
    NJ_REG_TREE_NODE *tree;                 /* 構文木格納領域 */
    NJ_INT16 s1, s2;                        /* 追加するNFA状態の番号 */
    NJ_INT16 ret;                           /* 戻り値 */
    NJ_CHAR temp_char[NJ_REG_CHAR_SIZE];    /* 登録文字バッファ */
    NJ_UINT8 continue_flag;                 /* 処理継続フラグ */

    stack->stack_num = 0;

    while ((index >= 0) || (stack->stack_num > 0)) {
        continue_flag = 0;

        if (index >= 0) {
            tree = &(regexp->tree.node[index]);

            switch (tree->operation) {
            case NJ_REG_OPERATION_CHAR:
                /* 文字による遷移 */
                ret = add_nfa_transition(regexp, entry, way_out, tree->info.c);
                break;
            case NJ_REG_OPERATION_ANY:
                /* 任意の1文字による遷移 */
                temp_char[0] = NJ_REG_TRANSITION_ANY;
                temp_char[1] = NJ_CHAR_NUL;
                ret = add_nfa_transition(regexp, entry, way_out, temp_char);
                break;
            case NJ_REG_OPERATION_RANGE:
                /* 範囲指定による遷移 */
                temp_char[0] = tree->info.range.lower;
                temp_char[1] = tree->info.range.upper;
                ret = add_nfa_transition(regexp, entry, way_out, temp_char);
                break;
            case NJ_REG_OPERATION_EMPTY:
                /* ε遷移 */
                temp_char[0] = NJ_REG_TRANSITION_EMPTY;
                temp_char[1] = NJ_CHAR_NUL;
                ret = add_nfa_transition(regexp, entry, way_out, temp_char);
                break;
            case NJ_REG_OPERATION_UNION:
                /* 選択のNFA生成 */
                /* 左の子ノードのNFA生成後に右の子ノードのNFAを生成する */
                nfa_push(stack, tree->operation, tree->info.children.right, -1, -1, entry, way_out);
                index = tree->info.children.left;
                continue_flag = 1;
                break;
            case NJ_REG_OPERATION_CLOSURE:
                /* 繰り返しのNFA生成 */
                s1 = generate_nstate(regexp);
                if (s1 < 0) {
                    ret = s1;
                    break;
                }
                s2 = generate_nstate(regexp);
                if (s2 < 0) {
                    ret = s2;
                    break;
                }
                temp_char[0] = NJ_REG_TRANSITION_EMPTY;
                temp_char[1] = NJ_CHAR_NUL;
                ret = add_nfa_transition(regexp, entry, s1, temp_char);
                if (ret < 0) {
                    break;
                }

                /* 左の子ノードのNFA生成後に右の子ノードのNFAを生成する */
                nfa_push(stack, tree->operation, -1, s1, s2, -1,way_out);
                index = tree->info.children.left;
                entry = s1;
                way_out = s2;
                continue_flag = 1;
                break;
            case NJ_REG_OPERATION_CONCAT:
            default:
                /* 連結のNFA生成 */
                s1 = generate_nstate(regexp);
                if (s1 < 0) {
                    ret = s1;
                    break;
                }

                /* 左の子ノードのNFA生成後に右の子ノードのNFAを生成する */
                nfa_push(stack, tree->operation, tree->info.children.right, s1, -1, -1, way_out);
                index = tree->info.children.left;
                way_out = s1;
                continue_flag = 1;
                break;
            }

            if (continue_flag != 0) {
                continue;
            }

            if (ret < 0) {
                return ret;
            }
        }

        /* 後回しにしていた処理がないか確認 */
        if ((info = nfa_pop(stack)) == NULL) {
            break;
        }
        if (info->operation == NJ_REG_OPERATION_UNION) {
            index = info->index;
            entry = info->entry;
            way_out = info->way_out;
        } else if (info->operation == NJ_REG_OPERATION_CLOSURE) {
            temp_char[0] = NJ_REG_TRANSITION_EMPTY;
            temp_char[1] = NJ_CHAR_NUL;
            ret = add_nfa_transition(regexp, info->state2, info->state1, temp_char);
            if (ret < 0) {
                return ret;
            }
            ret = add_nfa_transition(regexp, info->state1, info->way_out, temp_char);
            if (ret < 0) {
                return ret;
            }
            index = -1;
        } else if (info->operation == NJ_REG_OPERATION_CONCAT) {
            index = info->index;
            entry = info->state1;
            way_out = info->way_out;
        } else {
            /* その他は何もしない */
        }
    }

    return 0;
}

/**
 * 構文木からNFAを生成する
 *
 * @param[in, out] *regexp   正規表現処理構造体
 * @param[in]      top_index 構文木の頂点インデックス
 *
 * @retval <0 エラー
 * @retval  0 生成成功
 */
NJ_INT16 build_nfa(NJ_REGEXP *regexp, NJ_INT16 top_index) {
    NJ_INT16 nfa_entry;    /* NFA開始状態 */
    NJ_INT16 nfa_exit;     /* NFA終了状態 */
    NJ_INT16 i;            /* ループ変数 */

    /* 作業領域の初期化 */
    regexp->nfa.nfa_transition_count = 0;
    regexp->nfa.nstate_num = 0;
    for (i = 0; i < NJ_REG_MAX_NSTATE; i++) {
        regexp->nfa.nstate[i] = -1;
    }

    /* NFAの初期状態のノードを割り当てる(初期状態は常に0) */
    nfa_entry = generate_nstate(regexp);
    if (nfa_entry < 0) {
        return nfa_entry; /*NCH*/
    }

    /* NFAの終了状態のノードを割り当てる(終了状態は常に1) */
    nfa_exit = generate_nstate(regexp);
    if (nfa_exit < 0) {
        return nfa_exit; /*NCH*/
    }

    /* NFAを生成する */
    return generate_nfa(regexp, top_index, nfa_entry, nfa_exit);
}


/**
 * NFA状態集合に状態が含まれているか確認する
 *
 * @param[in] *state NFA状態集合
 * @param[in] s      確認するNFA状態
 *
 * @retval !=0 含む
 * @retval   0 含まない
 */
NJ_UINT8 is_nstate_included(NJ_REG_NSTATE_SET *state, NJ_INT16 s) {
    NJ_INT16 array_index = 0;    /* 配列要素番号 */
    NJ_UINT8 bit_index;          /* ビット位置 */
    NJ_UINT8 check_bit = 0;      /* AND演算の対象ビット */

    if (s >= 0) {
        array_index = (NJ_INT16)(s / 8);
        bit_index = (NJ_UINT8)(s % 8);
        check_bit = 1;
        check_bit <<= bit_index;
    }
    return state->nstate_set[array_index] & check_bit;
}

/**
 * NFA状態集合に状態を追加する
 *
 * @param[in] *state NFA状態集合
 * @param[in] s      追加するNFA状態
 */
NJ_VOID add_nstate_to_state_set(NJ_REG_NSTATE_SET *state, NJ_INT16 s) {
    NJ_INT16 array_index;    /* 配列要素番号 */
    NJ_UINT8 bit_index;      /* ビット位置 */
    NJ_UINT8 add_bit;        /* OR演算の対象ビット */

    if (s >= 0) {
        array_index = (NJ_INT16)(s / 8);
        bit_index = (NJ_UINT8)(s % 8);
        add_bit = 1;
        add_bit <<= bit_index;
        state->nstate_set[array_index] |= add_bit;
    }
    return;
}

/**
 * NFA状態集合をマージする
 *
 * @param[in, out] *dest マージ先NFA状態集合
 * @param[in]      *src  マージ元NFA状態集合
 */
NJ_VOID merge_nstate_set(NJ_REG_NSTATE_SET *dest, NJ_REG_NSTATE_SET *src) {
    NJ_INT16 i;
    for (i = 0; i < NJ_REG_NSTATE_SET_SIZE; i++) {
        dest->nstate_set[i] |= src->nstate_set[i];
    }
    return;
}

/**
 * NFA状態集合にNFA状態を追加する
 * 同時にNFA状態からε遷移で移動できるNFA状態も追加する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      *state  NFA状態集合
 * @param[in]      s       追加するNFA状態
 */
NJ_VOID mark_empty_transition(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *state, NJ_INT16 s) {
    NJ_REG_EMPTY_TRANSITION_STACK *stack = &(regexp->work.empty_transition_stack);
                                              /* スタック情報 */
    NJ_REG_NFA *nfa = &(regexp->nfa);         /* NFA格納領域 */
    NJ_REG_NFA_TRANSITION *nfa_transition;    /* NFA状態遷移格納領域 */
    NJ_INT16 index;                           /* 状態遷移情報のインデックス */
    NJ_UINT8 recursion_flag = 0;              /* 再帰処理フラグ */

    stack->stack_num = 0;

    /* 指定されたNFA状態の遷移情報先頭を取得 */
    index = nfa->nstate[s];
    /* 最初のスタックを積む */
    stack->stack_num++;
    while (stack->stack_num > 0) {
        if (recursion_flag == 0) {
            stack->stack_num--;
        } else {
            recursion_flag = 0;
        }

        /* NFA状態集合に指定のNFA状態を追加する */
        add_nstate_to_state_set(state, s);
        while (index >= 0) {
            nfa_transition = &(nfa->nfa_transition[index]);
            if ((nfa_transition->c[0] == NJ_REG_TRANSITION_EMPTY) &&
                (is_nstate_included(state, nfa_transition->to) == 0)) {
                /* ε遷移がある場合、遷移先からのε遷移を先に調べる
                   その後、続きの処理に戻ってくるため続きの情報をスタックに積んでおく */
                if (stack->stack_num >= NJ_REG_EMPTY_TRANSITION_STACK_SIZE) {
                    return; /*NCH*/
                }
                stack->elements[stack->stack_num] = nfa_transition->next_index;
                stack->stack_num++;
                s = nfa_transition->to;
                index = nfa->nstate[s];
                recursion_flag = 1;
                break;
            }

            index = nfa_transition->next_index;
        }
        if (recursion_flag != 0) {
            /* ε遷移先のε遷移を調べる処理に進む */
            continue;
        }

        if (stack->stack_num > 0) {
            /* 積んでおいたスタックの処理に戻る */
            index = stack->elements[stack->stack_num - 1];
        }
    }
    return;
}

/**
 * NFA状態集合に対しε遷移で遷移可能なすべてのNFA状態を追加する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      *state  NFA状態集合
 */
NJ_VOID collect_empty_transition(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *state) {
    NJ_INT16 i;    /* ループ変数 */

    for (i = 0; i < regexp->nfa.nstate_num; i++) {
        if (is_nstate_included(state, i) != 0) {
            mark_empty_transition(regexp, state, i);
        }
    }
    return;
}

/**
 * 2つのNFA状態集合が等しいか調べる
 *
 * @param[in] *a NFA状態集合a
 * @param[in] *b NFA状態集合b
 *
 * @retval 0 等しい
 * @retval 1 等しくない
 */
NJ_UINT8 compare_nstate(NJ_REG_NSTATE_SET *a, NJ_REG_NSTATE_SET *b) {
    NJ_INT16 i;    /* ループ変数 */

    for (i = 0; i < NJ_REG_NSTATE_SET_SIZE; i++) {
        if (a->nstate_set[i] != b->nstate_set[i]) {
            return 1;
        }
    }
    return 0;
}

/**
 * NFA状態集合をDFAに登録する
 * 終了状態を含んでいればacceptedフラグをセットする
 * すでにDFAに登録されていたら登録済みのDFA状態を
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      *s      NFA状態集合
 *
 * @retval <0 エラー
 * @retval >0 登録したインデックス
 */
NJ_INT16 regist_dstate(NJ_REGEXP *regexp, NJ_REG_NSTATE_SET *s) {
    NJ_REG_DFA *dfa = &(regexp->dfa);    /* DFA格納領域 */
    NJ_INT16 i;                          /* ループ変数 */

    /* NFA状態sがすでにDFAに登録されていたら、何もしないでリターンする */
    for (i = 0; i < dfa->dstate_num; i++) {
        if (compare_nstate(&(dfa->dstate[i].nstate_set), s) == 0) {
            return i;
        }
    }

    /* DFA状態数が多すぎないかチェック */
    if (dfa->dstate_num >= NJ_REG_MAX_DSTATE) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DSTATE_NUM_OVER);
    }

    /* DFAに必要な情報をセットする */
    dfa->dstate[dfa->dstate_num].nstate_set = *s;
    dfa->dstate[dfa->dstate_num].visited = 0;
    if (is_nstate_included(s, NJ_REG_NFA_EXIT) == 0) {
        dfa->dstate[dfa->dstate_num].accepted = 0;
    } else {
        dfa->dstate[dfa->dstate_num].accepted = 1;
    }
    dfa->dstate[dfa->dstate_num].transition_head_index = -1;
    dfa->dstate_num++;

    return (NJ_INT16)(dfa->dstate_num - 1);
}

/**
 * 未処理のDFA状態を探す
 *
 * @param[in] *regexp 正規表現処理構造体
 *
 * @retval   NULL 見つからなかった
 * @retval !=NULL 未処理のDFA状態ポインタ
 */
NJ_REG_DSTATE *fetch_unvisited_dstate(NJ_REGEXP *regexp) {
    NJ_REG_DFA *dfa = &(regexp->dfa);    /* DFA格納領域 */
    NJ_INT16 i;                          /* ループ変数 */

    for (i = 0; i < dfa->dstate_num; i++) {
        if (dfa->dstate[i].visited == 0) {
            return &(dfa->dstate[i]);
        }
    }
    return NULL;
}

/**
 * DFA状態から遷移可能なNFA状態リストを取得する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 * @param[in]      *dstate DFA状態
 *
 * @retval  -1 遷移可能な状態なし
 * @retval >=0 リストの先頭インデックス
 * @retval  <0 エラー(-1以外)
 */
NJ_INT16 compute_reachable_nstate(NJ_REGEXP *regexp, NJ_REG_DSTATE *dstate) {
    NJ_REG_NFA *nfa = &(regexp->nfa);          /* NFA格納領域 */
    NJ_REG_DFA *dfa = &(regexp->dfa);          /* DFA格納領域 */
    NJ_REG_NFA_TRANSITION *nfa_transition;     /* NFA状態遷移格納領域 */
    NJ_REG_NFA_TRANSITION copy_nfa_transition; /* NFA状態遷移格納領域一時保持用 */
    NJ_REG_NFA_TRANSITION *temp_nfa_transition;/* NFA状態遷移格納領域一時保持用 */
    NJ_REG_NSTATE_SET_TRANSITION *nstate_set_transition = NULL;
                                               /* NFA状態集合遷移 */
    NJ_REG_NSTATE_SET_TRANSITION *merge_transition_nstate_set = NULL;
                                               /* マージするNFA状態集合遷移 */
    NJ_REG_NSTATE_SET_TRANSITION *any_transition_nstate_set = NULL;
                                               /* ANYによるNFA状態集合遷移 */
    NJ_REG_NSTATE_SET_TRANSITION *temp_nstate_set_transition = NULL;
                                               /* NFA状態集合遷移一時保持用 */
    NJ_REG_NSTATE_SET *nstate_set;             /* NFA状態集合 */
    NJ_INT16 i, j;                             /* ループ変数 */
    NJ_INT16 nstate_index;                     /* NFA状態遷移のインデックス */
    NJ_INT16 nstate_set_transition_index;      /* NFA状態集合遷移のインデックス */
    NJ_INT16 previous_index = -1;              /* NFA状態集合遷移の直前のインデックス */
    NJ_INT16 merge_index = -1;                 /* マージするNFA状態集合遷移のインデックス */
    NJ_INT16 any_transition_index = -1;        /* ANYによるNFA状態集合遷移のインデックス */
    NJ_INT16 result = -1;                      /* 戻り値 */
    NJ_UINT16 lower;                           /* 範囲指定下限 */
    NJ_UINT16 upper;                           /* 範囲指定上限 */
    NJ_UINT16 target_lower;                    /* 範囲指定ターゲット */
    NJ_UINT16 target_upper;                    /* 範囲指定ターゲット */
    NJ_INT8 replace_flag = 0;                  /* 順番の入れ替えが必要なフラグ */

    nstate_set = &(dstate->nstate_set);
    dfa->nstate_set_transition_count = 0;

    /* すべてのNFA状態を順に調べる */
    for (i = 0; i < regexp->nfa.nstate_num; i++) {

        /* NFA状態iがDFA状態dstateに含まれていれば、以下の処理を行う */
        if (is_nstate_included(nstate_set, i) != 0) {

            /* NFA状態iから遷移可能なNFA状態をすべて調べてリストにする */
            nstate_index = nfa->nstate[i];
            while (nstate_index >= 0) {
                copy_nfa_transition = nfa->nfa_transition[nstate_index];
                nfa_transition = &copy_nfa_transition;
                /* ε遷移は除外する */
                if (nfa_transition->c[0] != NJ_REG_TRANSITION_EMPTY) {
                    previous_index = -1;
                    nstate_set_transition_index = result;
                    while (nstate_set_transition_index != -1) {
                        nstate_set_transition = &(dfa->nstate_set_transition[nstate_set_transition_index]);
                        if (nj_strncmp(nstate_set_transition->c, nfa_transition->c, NJ_REG_CHAR_SIZE) == 0) {
                            /* 同じ文字による遷移をNFA状態集合に追加 */
                            add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);
                            break;
                        }

                        if ((nfa_transition->c[1] != NJ_CHAR_NUL) && (NJ_CHAR_LEN(nfa_transition->c) == 1)) {
                            /* 範囲指定の判定(エンディアンの反転が必要) */
                            lower = NJ_REG_INVERT_ENDIAN(nfa_transition->c[0]);
                            upper = NJ_REG_INVERT_ENDIAN(nfa_transition->c[1]);

                            if (nstate_set_transition->c[1] == NJ_CHAR_NUL) {
                                target_lower = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[0]);
                                if ((lower <= target_lower) && (target_lower <= upper)) {
                                    /* 確認中の遷移が範囲指定で、既にその範囲内の文字による遷移がある場合 */
                                    /* 文字による遷移に、範囲指定の遷移先のNFA状態を追加する */
                                    add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);
                                    /* 遷移情報の順番を入れ替えるためインデックスを覚えておく */
                                    merge_index = previous_index;
                                    merge_transition_nstate_set = nstate_set_transition;
                                    replace_flag = 1;
                                }
                            }

                            if ((nstate_set_transition->c[1] != NJ_CHAR_NUL) && (NJ_CHAR_LEN(nstate_set_transition->c) == 1)) {
                                target_lower = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[0]);
                                target_upper = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[1]);
                                /* 確認中の遷移が範囲指定で、既に範囲が重複する範囲指定があるか確認 */
                                if ((target_lower <= lower) && (lower <= target_upper) &&
                                    (target_lower <= upper) && (upper <= target_upper)) {
                                    /* 確認中の遷移が内包されるパターン
                                         ┌─┐  ←確認中の遷移の範囲指定
                                       └───┘←既に解析済みの範囲指定
                                       重複部を同一範囲による遷移とし、範囲を狭める
                                       両端は新たに遷移情報を追加する */
                                    if (lower != target_lower) {
                                        /* 左端 */
                                        if (dfa->nstate_set_transition_count >= NJ_REG_MAX_NSTATE_SET_TRANSITION) {
                                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DFA_TRANSITION_NUM_OVER);
                                        }
                                        temp_nstate_set_transition = &(dfa->nstate_set_transition[dfa->nstate_set_transition_count]);
                                        dfa->nstate_set_transition_count++;
                                        for (j = 0; j < NJ_REG_NSTATE_SET_SIZE; j++) {
                                            temp_nstate_set_transition->to.nstate_set[j] = 0;
                                        }
                                        temp_nstate_set_transition->c[0] = nstate_set_transition->c[0];
                                        temp_nstate_set_transition->c[1] = NJ_REG_INVERT_ENDIAN(lower - 1);
                                        merge_nstate_set(&(temp_nstate_set_transition->to), &(nstate_set_transition->to));

                                        temp_nstate_set_transition->next_index = result;
                                        result = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                                    }
                                    if (upper != target_upper) {
                                        /* 右端 */
                                        if (dfa->nstate_set_transition_count >= NJ_REG_MAX_NSTATE_SET_TRANSITION) {
                                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DFA_TRANSITION_NUM_OVER);
                                        }
                                        temp_nstate_set_transition = &(dfa->nstate_set_transition[dfa->nstate_set_transition_count]);
                                        dfa->nstate_set_transition_count++;
                                        for (j = 0; j < NJ_REG_NSTATE_SET_SIZE; j++) {
                                            temp_nstate_set_transition->to.nstate_set[j] = 0;
                                        }
                                        temp_nstate_set_transition->c[0] = NJ_REG_INVERT_ENDIAN(upper + 1);
                                        temp_nstate_set_transition->c[1] = nstate_set_transition->c[1];
                                        merge_nstate_set(&(temp_nstate_set_transition->to), &(nstate_set_transition->to));

                                        temp_nstate_set_transition->next_index = result;
                                        result = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                                    }

                                    /* 登録済みの情報の範囲を狭めて状態を追加する */
                                    nstate_set_transition->c[0] = nfa_transition->c[0];
                                    nstate_set_transition->c[1] = nfa_transition->c[1];
                                    add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);

                                    /* これ以上の追加は不要のためループを抜ける */
                                    break;

                                } else if ((target_lower <= lower) && (lower <= target_upper)) {
                                    /* 確認中の遷移の下限が重複するパターン
                                         ┌─┐  ←確認中の遷移の範囲指定
                                       └─┘    ←既に解析済みの範囲指定
                                       重複部を同一範囲による遷移とし、範囲を狭める
                                       左端は新たに遷移情報を追加する、右端を確認中の遷移に更新する */
                                    if (lower != target_lower) {
                                        /* 左端 */
                                        if (dfa->nstate_set_transition_count >= NJ_REG_MAX_NSTATE_SET_TRANSITION) {
                                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DFA_TRANSITION_NUM_OVER);
                                        }
                                        temp_nstate_set_transition = &(dfa->nstate_set_transition[dfa->nstate_set_transition_count]);
                                        dfa->nstate_set_transition_count++;
                                        for (j = 0; j < NJ_REG_NSTATE_SET_SIZE; j++) {
                                            temp_nstate_set_transition->to.nstate_set[j] = 0;
                                        }
                                        temp_nstate_set_transition->c[0] = nstate_set_transition->c[0];
                                        temp_nstate_set_transition->c[1] = NJ_REG_INVERT_ENDIAN(lower - 1);
                                        merge_nstate_set(&(temp_nstate_set_transition->to), &(nstate_set_transition->to));

                                        temp_nstate_set_transition->next_index = result;
                                        result = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                                    }

                                    /* 登録済みの情報の範囲を狭めて状態を追加する */
                                    nstate_set_transition->c[0] = nfa_transition->c[0];
                                    add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);

                                    if (upper != target_upper) {
                                        /* 右端 */
                                        nfa_transition->c[0] = NJ_REG_INVERT_ENDIAN(target_upper + 1);
                                    }

                                } else if ((target_lower <= upper) && (upper <= target_upper)) {
                                    /* 確認中の遷移の上限が重複するパターン
                                       ┌─┐    ←確認中の遷移の範囲指定
                                         └─┘  ←既に解析済みの範囲指定
                                       重複部を同一範囲による遷移とし、範囲を狭める
                                       右端は新たに遷移情報を追加する、左端を確認中の遷移に更新する */
                                    if (upper != target_upper) {
                                        /* 右端 */
                                        if (dfa->nstate_set_transition_count >= NJ_REG_MAX_NSTATE_SET_TRANSITION) {
                                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DFA_TRANSITION_NUM_OVER);
                                        }
                                        temp_nstate_set_transition = &(dfa->nstate_set_transition[dfa->nstate_set_transition_count]);
                                        dfa->nstate_set_transition_count++;
                                        for (j = 0; j < NJ_REG_NSTATE_SET_SIZE; j++) {
                                            temp_nstate_set_transition->to.nstate_set[j] = 0;
                                        }
                                        temp_nstate_set_transition->c[0] = NJ_REG_INVERT_ENDIAN(upper + 1);
                                        temp_nstate_set_transition->c[1] = nstate_set_transition->c[1];
                                        merge_nstate_set(&(temp_nstate_set_transition->to), &(nstate_set_transition->to));

                                        temp_nstate_set_transition->next_index = result;
                                        result = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                                    }

                                    /* 登録済みの情報の範囲を狭めて状態を追加する */
                                    nstate_set_transition->c[1] = nfa_transition->c[1];
                                    add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);

                                    if (lower != target_lower) {
                                        /* 左端 */
                                        nfa_transition->c[1] = NJ_REG_INVERT_ENDIAN(target_lower - 1);
                                    }

                                } else if ((lower <= target_lower) && (target_lower <= upper) &&
                                    (lower <= target_upper) && (target_upper <= upper)) {
                                    /* 確認中の遷移が内包するパターン
                                       ┌───┐←確認中の遷移の範囲指定
                                         └─┘  ←既に解析済みの範囲指定
                                       重複部を同一範囲による遷移とする
                                       左端を確認中の遷移に更新する、右端はNFA遷移に追加する */
                                    if (upper != target_upper) {
                                        /* 右端 */
                                        if (nfa->nfa_transition_count >= NJ_REG_MAX_NFA_TRANSITION) {
                                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_NFA_TRANSITION_NUM_OVER);
                                        }

                                        temp_nfa_transition = &(nfa->nfa_transition[nfa->nfa_transition_count]);
                                        nfa->nfa_transition_count++;

                                        temp_nfa_transition->c[0] = NJ_REG_INVERT_ENDIAN(target_upper + 1);
                                        temp_nfa_transition->c[1] = nfa_transition->c[1];
                                        temp_nfa_transition->to = nfa_transition->to;
                                        temp_nfa_transition->next_index = nfa_transition->next_index;
                                        nfa_transition->next_index = (NJ_INT16)(nfa->nfa_transition_count - 1);
                                    }

                                    /* 状態を追加する */
                                    add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);

                                    if (lower != target_lower) {
                                        /* 左端 */
                                        nfa_transition->c[1] = NJ_REG_INVERT_ENDIAN(target_lower - 1);
                                    }
                                } else {
                                    /* 重複なし */
                                }
                            }

                        } else if (nfa_transition->c[1] == NJ_CHAR_NUL) {
                            if ((nstate_set_transition->c[1] != NJ_CHAR_NUL) && (NJ_CHAR_LEN(nstate_set_transition->c) == 1)) {
                                /* 範囲指定の判定(エンディアンの反転が必要) */
                                lower = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[0]);
                                upper = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[1]);
                                target_lower = NJ_REG_INVERT_ENDIAN(nfa_transition->c[0]);

                                if ((lower <= target_lower) && (target_lower <= upper)) {
                                    /* 確認中の遷移が文字による遷移で、既にその文字を含む範囲指定がある場合 */
                                    /* NFA状態集合生成後に範囲指定の状態をマージするため、直前インデックスを覚えておく */
                                    merge_transition_nstate_set = nstate_set_transition;
                                }
                            }
                        } else {
                            /* サロゲートペア文字は重複確認不要 */
                        }

                        previous_index = nstate_set_transition_index;
                        nstate_set_transition_index = nstate_set_transition->next_index;
                    }

                    if (nstate_set_transition_index == -1) {
                        if (dfa->nstate_set_transition_count >= NJ_REG_MAX_NSTATE_SET_TRANSITION) {
                            return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_DFA_TRANSITION_NUM_OVER);
                        }
                        /* 同じ文字による遷移がない場合、
                           NFA状態集合の遷移を生成し、リストに追加する */
                        nstate_set_transition = &(dfa->nstate_set_transition[dfa->nstate_set_transition_count]);
                        dfa->nstate_set_transition_count++;
                        for (j = 0; j < NJ_REG_NSTATE_SET_SIZE; j++) {
                            nstate_set_transition->to.nstate_set[j] = 0;
                        }
                        nj_strncpy(nstate_set_transition->c, nfa_transition->c, NJ_REG_CHAR_SIZE);
                        add_nstate_to_state_set(&(nstate_set_transition->to), nfa_transition->to);

                        if (replace_flag != 0) {
                            /* 順番を入れ替える */
                            if (merge_index >= 0) {
                                previous_index = merge_index;
                                merge_index = dfa->nstate_set_transition[previous_index].next_index;
                                dfa->nstate_set_transition[previous_index].next_index = merge_transition_nstate_set->next_index;
                                nstate_set_transition->next_index = result;
                                merge_transition_nstate_set->next_index = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                                result = merge_index;
                            } else {
                                nstate_set_transition->next_index = merge_transition_nstate_set->next_index;
                                merge_transition_nstate_set->next_index = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                            }
                            replace_flag = 0;
                        } else {
                            if (merge_transition_nstate_set != NULL) {
                                /* 重複がある場合のマージ */
                                merge_nstate_set(&(nstate_set_transition->to), &(merge_transition_nstate_set->to));
                                merge_transition_nstate_set = NULL;
                            }

                            nstate_set_transition->next_index = result;
                            result = (NJ_INT16)(dfa->nstate_set_transition_count - 1);
                        }

                        /* ANYによる遷移の場合はインデックスと情報を覚えておく */
                        if (nfa_transition->c[0] == NJ_REG_TRANSITION_ANY) {
                            any_transition_index = result;
                            any_transition_nstate_set = &(dfa->nstate_set_transition[any_transition_index]);
                        }
                    }
                }

                nstate_index = nfa_transition->next_index;
            }
        }
    }

    /* ANYの解析を行う */
    if ((any_transition_index >= 0) && (any_transition_nstate_set->next_index >= 0)) {
        /* ANYによる遷移はリストの末尾に配置するため詰める */
        if (result == any_transition_index) {
            result = any_transition_nstate_set->next_index;
        }

        nstate_set_transition_index = result;
        while (nstate_set_transition_index >= 0) {
            nstate_set_transition = &(dfa->nstate_set_transition[nstate_set_transition_index]);
            if (nstate_set_transition->c[0] != NJ_REG_TRANSITION_ANY) {
                /* ANY以外の遷移に、ANYの遷移先の状態をマージする */
                merge_nstate_set(&(nstate_set_transition->to), &(any_transition_nstate_set->to));
            }

            if (nstate_set_transition->next_index == any_transition_index) {
                /* ANYによる遷移はリストの末尾に配置するため詰める */
                nstate_set_transition->next_index = any_transition_nstate_set->next_index;
            }

            nstate_set_transition_index = nstate_set_transition->next_index;
        }

        /* ANYによる遷移はリストの末尾に配置する */
        nstate_set_transition->next_index = any_transition_index;
        any_transition_nstate_set->next_index = -1;
    }

    /* 作成したリストの先頭を返す */
    return result;
}

/**
 * NFAをDFAに変換する
 *
 * @param[in, out] *regexp 正規表現処理構造体
 *
 * @retval <0 エラー
 * @retval  0 変換成功
 */
NJ_INT16 convert_nfa_to_dfa(NJ_REGEXP *regexp) {
    NJ_REG_DFA *dfa = &(regexp->dfa);    /* DFA格納領域 */
    NJ_REG_DSTATE *dstate;               /* DFA状態 */
    NJ_REG_NSTATE_SET_TRANSITION *nstate_set_transition;
                                         /* NFA状態集合遷移 */
    NJ_REG_DFA_TRANSITION  *dfa_transition;
                                         /* DFA遷移 */
    NJ_INT16 dfa_transition_index;       /* DFA遷移のインデックス保持用 */
    NJ_INT16 previous_transition_index;  /* 前回DFA遷移のインデックス保持用 */
    NJ_INT16 i;                          /* ループ変数 */
    NJ_INT16 index;                      /* NFA状態集合遷移のインデックス */
    NJ_INT16 ret;                        /* 戻り値 */

    /* 初期化 */
    dfa->nstate_set_transition_count = 0;
    dfa->dfa_transition_count = 0;
    dfa->dstate_num = 0;

    /* DFAの初期状態を登録する */
    for (i = 0; i < NJ_REG_NSTATE_SET_SIZE; i++) {
        dfa->initial_nstate_set.nstate_set[i] = 0;
    }
    add_nstate_to_state_set(&(dfa->initial_nstate_set), NJ_REG_NFA_ENTRY);
    collect_empty_transition(regexp, &(dfa->initial_nstate_set));
    ret = regist_dstate(regexp, &(dfa->initial_nstate_set));
    if (ret < 0) {
        return ret; /*NCH*/
    }

    /* 未処理のDFA状態があれば、それを取り出して処理する */
    while ((dstate = fetch_unvisited_dstate(regexp)) != NULL ) {

        /* 処理済みのフラグを立てる */
        dstate->visited = 1;

        /* 状態dstateから遷移可能なDFA状態をすべてDFAに登録する */
        index = compute_reachable_nstate(regexp, dstate);
        if (index < 0) {
            if (NJ_GET_ERR_CODE(index) == NJ_ERR_REG_DFA_TRANSITION_NUM_OVER) {
                /* 処理済みフラグを降ろして処理を終了する */
                dstate->visited = 0;
                return 0;
            } else if (NJ_GET_ERR_CODE(index) == NJ_ERR_REG_NFA_TRANSITION_NUM_OVER) {
                /* NFA状態遷移のバッファ不足 */
                return index;
            } else {
                /* 後続処理に続く */
            }
        }
        previous_transition_index = -1;
        while (index != -1) {
            nstate_set_transition = &(dfa->nstate_set_transition[index]);

            /* NFA状態集合のε遷移を求める */
            collect_empty_transition(regexp, &(nstate_set_transition->to));

            /* NFA状態集合遷移からDFA状態遷移を生成する */
            if (dfa->dfa_transition_count >= NJ_REG_MAX_DFA_TRANSITION) {
                /* 処理済みフラグを降ろして処理を終了する */
                dstate->visited = 0;
                return 0;
            }
            dfa_transition = &(dfa->dfa_transition[dfa->dfa_transition_count]);
            dfa->dfa_transition_count++;
            nj_strncpy(dfa_transition->c, nstate_set_transition->c, NJ_REG_CHAR_SIZE);

            /* NFA状態集合をDFAに登録する */
            ret = regist_dstate(regexp, &(nstate_set_transition->to));
            if (ret < 0) {
                /* 処理済みフラグを降ろして処理を終了する */
                dstate->visited = 0;
                return 0;
            }
            dfa_transition->to = ret;
            dfa_transition->next_index = -1;
            dfa_transition_index = (NJ_INT16)(dfa->dfa_transition_count - 1);
            if (dstate->transition_head_index < 0) {
                /* 各DFA状態からの遷移情報の先頭を格納する */
                dstate->transition_head_index = dfa_transition_index;
            }
            if (previous_transition_index >= 0) {
                /* DFA遷移のリストをつなげる */
                dfa->dfa_transition[previous_transition_index].next_index = dfa_transition_index;
            }
            /* リスト構造のためインデックスを覚えておく */
            previous_transition_index = dfa_transition_index;

            index = nstate_set_transition->next_index;
        }
    }

    return 0;
}

/************************************************/
/*          パターンマッチ 内部処理             */
/************************************************/
/**
 * 文字列探索の実行
 *
 * @param[in] *str    探索元文字列
 * @param[in] *target 探索対象文字列
 *
 * @retval >=0 マッチング開始位置(探索成功)
 * @retval  -1 探索失敗
 */
NJ_INT16 string_search(NJ_CHAR *str, NJ_CHAR* target) {
    NJ_UINT16 str_len = nj_strlen(str);          /* 探索元文字列長 */
    NJ_UINT16 target_len = nj_strlen(target);    /* 探索対象文字列長 */
    NJ_INT16 i, j;                               /* ループ変数 */

    if ((str_len == 0) || (target_len == 0)) {
        /* 空文字は探索失敗とする */
        return (-1); /*NCH*/
    }

    /* 探索元のマッチング位置を先頭から順に1文字ずつずらす */
    for (i = 0; i <= (str_len - target_len); i++) {
        for (j = 0; (j < target_len) && (target[j] == str[i + j]); j++) {
            /* jのカウントアップのみのループのため、
               ループ内の処理なし */
        }
        if (j == target_len) {
            /* 探索成功 */
            return i;
        }
    }

    /* 探索失敗 */
    return (-1);
}

/**
 * DFA状態遷移の実行
 *
 * @param[in] *regexp 正規表現処理構造体
 * @param[in] *state  遷移元DFA状態
 * @param[in] *c      入力文字
 *
 * @retval !=NULL 遷移先のDFA状態
 * @retval   NULL 遷移先なし
 */
NJ_REG_DSTATE *next_dstate(NJ_REGEXP *regexp, NJ_REG_DSTATE *state, NJ_CHAR *c) {
    NJ_REG_DFA_TRANSITION *transition;    /* DFA遷移 */
    NJ_INT16 index;                       /* DFA遷移のインデックス */
    NJ_UINT16 lower;                      /* 範囲指定下限 */
    NJ_UINT16 upper;                      /* 範囲指定上限 */
    NJ_UINT16 target;                     /* 範囲指定ターゲット */

    index = state->transition_head_index;
    while (index != -1) {
        transition = &(regexp->dfa.dfa_transition[index]);
        if (transition->c[0] == NJ_REG_TRANSITION_ANY) {
            /* 任意の1文字の遷移のため、常に遷移可能 */
            return &(regexp->dfa.dstate[transition->to]);
        }
        if (NJ_CHAR_LEN(transition->c) > 1) {
            /* サロゲートペア文字の判定 */
            if (nj_strncmp(c, transition->c, NJ_REG_CHAR_SIZE) == 0) {
                return &(regexp->dfa.dstate[transition->to]);
            }
        } else if (transition->c[1] != NJ_CHAR_NUL) {
            /* 範囲指定の判定(エンディアンの反転が必要) */
            lower = NJ_REG_INVERT_ENDIAN(transition->c[0]);
            upper = NJ_REG_INVERT_ENDIAN(transition->c[1]);
            target = NJ_REG_INVERT_ENDIAN(*c);
            if ((lower <= target) && (target <= upper)) {
                return &(regexp->dfa.dstate[transition->to]);
            }
        } else {
            /* 通常(2バイト)文字の判定 */
            if (*c == transition->c[0]) {
                return &(regexp->dfa.dstate[transition->to]);
            }
        }

        index = transition->next_index;
    }

    return NULL;
}

/**
 * DFA状態遷移の実行(On-the-Flyで使用)
 *
 * @param[in] *regexp     正規表現処理構造体
 * @param[in] *state_from 遷移元DFA状態
 * @param[in] *state_to   遷移先DFA状態
 * @param[in] *c          入力文字
 *
 * @retval  0 遷移先なし
 * @retval  1 遷移先あり
 * @retval <0 エラー
 */
NJ_INT16 next_dstate_on_the_fly(NJ_REGEXP *regexp, NJ_REG_DSTATE *dstate_from, NJ_REG_DSTATE *dstate_to, NJ_CHAR *c) {
    NJ_REG_DFA *dfa = &(regexp->dfa);    /* DFA格納領域 */
    NJ_REG_NSTATE_SET_TRANSITION *nstate_set_transition = NULL;
                                         /* NFA状態集合遷移 */
    NJ_INT16 i;                          /* ループ変数 */
    NJ_INT16 index;                      /* NFA状態集合遷移のインデックス */
    NJ_UINT16 lower;                     /* 範囲指定下限 */
    NJ_UINT16 upper;                     /* 範囲指定上限 */
    NJ_UINT16 target;                    /* 範囲指定ターゲット */

    /* 状態dstate_fromから遷移可能なDFA状態を探す */
    index = compute_reachable_nstate(regexp, dstate_from);
    if ((index < 0) &&
        ((NJ_GET_ERR_CODE(index) == NJ_ERR_REG_DFA_TRANSITION_NUM_OVER) ||
         (NJ_GET_ERR_CODE(index) == NJ_ERR_REG_NFA_TRANSITION_NUM_OVER))) {
        return index;
    }
    while (index != -1) {
        nstate_set_transition = &(dfa->nstate_set_transition[index]);
        if (nstate_set_transition->c[0] == NJ_REG_TRANSITION_ANY) {
            /* 任意 の1文字の遷移のため、常に遷移可能 */
            break;
        }
        if (NJ_CHAR_LEN(nstate_set_transition->c) > 1) {
            /* サロゲートペア文字の判定 */
            if (nj_strncmp(c, nstate_set_transition->c, NJ_REG_CHAR_SIZE) == 0) {
                break;
            }
        } else if (nstate_set_transition->c[1] != NJ_CHAR_NUL) {
            /* 範囲指定の判定(エンディアンの反転が必要) */
            lower = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[0]);
            upper = NJ_REG_INVERT_ENDIAN(nstate_set_transition->c[1]);
            target = NJ_REG_INVERT_ENDIAN(*c);
            if ((lower <= target) && (target <= upper)) {
                break;
            }
        } else {
            /* 通常(2バイト)文字の判定 */
            if (*c == nstate_set_transition->c[0]) {
                break;
            }
        }

        index = nstate_set_transition->next_index;
    }

    if (index != -1) {
        /* 遷移先のDFAが見つかった */
        /* NFA状態集合のε遷移を求める */
        collect_empty_transition(regexp, &(nstate_set_transition->to));

        /* 同一のNFA状態集合がすでにDFAに登録されていたら、内容をコピーする */
        for (i = 0; i < dfa->dstate_num; i++) {
            if (compare_nstate(&(dfa->dstate[i].nstate_set), &(nstate_set_transition->to)) == 0) {
                *dstate_to = dfa->dstate[i];
                return 1;
            }
        }

        /* NFA状態集合をDFAに書き込む */
        dstate_to->nstate_set = nstate_set_transition->to;
        dstate_to->visited = 0;
        if (is_nstate_included(&(nstate_set_transition->to), NJ_REG_NFA_EXIT) == 0) {
            dstate_to->accepted = 0;
        } else {
            dstate_to->accepted = 1;
        }
        dstate_to->transition_head_index = -1;

        return 1;
    }

    return 0;
}

/************************************************/
/*                 公 開 関 数                  */
/************************************************/
/**
 * 正規表現パターンコンパイル
 *
 * @param[in, out] *regexp  正規表現処理構造体
 * @param[in]      *pattern 正規表現パターン文字列
 *
 * @retval  1 コンパイル成功
 * @retval <0 エラー
 */
NJ_INT16 njex_regexp_compile(NJ_REGEXP *regexp, NJ_CHAR *pattern) {
    NJ_INT16 ret;    /* 戻り値 */

    /* パラメータチェック */
    if (regexp == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_REGEXP_NULL);
    }
    if (pattern == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_PATTERN_NULL);
    }
    if (nj_strlen(pattern) > NJ_REG_MAX_PATTERN_LEN) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_COMPILE, NJ_ERR_REG_PATTERN_TOO_LONG);
    }

    /* 入力文字列をコピーし、解析中位置を先頭に設定 */
    nj_strcpy(regexp->input_pattern, pattern);
    regexp->tree.current_pattern_pos = regexp->input_pattern;

    /* アンカーが含まれるか確認 */
    check_anchor(regexp);

    /* マッチング処理高速化のため、
       先頭が固定文字列の場合は固定部分を保存 */
    store_fixed_string(regexp);

    /* 正規表現パターンから構文木を生成する */
    ret = build_syntax_tree(regexp);
    if (ret < 0) {
        return ret;
    }

    /* 構文木からNFAを生成する */
    ret = build_nfa(regexp, regexp->tree.tree_top);
    if (ret < 0) {
        return ret;
    }

    /* NFAからDFAを生成する */
    ret = convert_nfa_to_dfa(regexp);
    if (ret < 0) {
        return ret;
    }

    return 1;
}

/**
 * 正規表現パターンマッチング
 *
 * @param[in] *regexp 正規表現処理構造体
 * @param[in] *target マッチング対象文字列
 *
 * @retval  1 マッチング成功
 * @retval  0 マッチング失敗
 * @retval <0 エラー
 */
NJ_INT16 njex_regexp_match(NJ_REGEXP *regexp, NJ_CHAR *target) {
    NJ_CHAR *start;                  /* DFA遷移開始位置 */
    NJ_CHAR *pchar;                  /* DFA遷移中文字列ポインタ */
    NJ_CHAR *max_match;              /* DFA遷移で到達した受理状態の最長位置 */
    NJ_REG_DSTATE *state;            /* DFA状態 */
    NJ_REG_DSTATE temp_state;        /* DFA状態(On-the-Flyで一時利用) */
    NJ_INT16 fixed_match_pos = 0;    /* 固定文字列マッチング位置 */
    NJ_UINT16 fixed_string_len;      /* 固定文字列長 */
    NJ_INT16 ret;                    /* 戻り値 */
    NJ_UINT8 is_anchor_head;         /* 先頭アンカー有無 */
    NJ_UINT8 is_anchor_end;          /* 末尾アンカー有無 */

    /* パラメータチェック */
    if (regexp == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_MATCH, NJ_ERR_REG_REGEXP_NULL);
    }
    if (target == NULL) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_MATCH, NJ_ERR_REG_TARGET_NULL);
    }
    if (nj_strlen(target) > NJ_MAX_RESULT_LEN) {
        return NJ_SET_ERR_VAL(NJ_FUNC_REG_MATCH, NJ_ERR_REG_TARGET_TOO_LONG);
    }

    /* 固定文字列の長さを取得しておく */
    fixed_string_len = nj_strlen(regexp->fixed_string);

    /* アンカー有無を取得しておく */
    is_anchor_head = NJ_REG_GET_ANCHOR_HEAD(regexp->anchor_flag);
    is_anchor_end = NJ_REG_GET_ANCHOR_END(regexp->anchor_flag);

    /* 文字列targetを1文字ずつずらしてパターンマッチする */
    start = target;
    while (*start != NJ_CHAR_NUL) {
        if (fixed_string_len > 0) {
            if (is_anchor_head != 0) {
                /* 先頭アンカー付きは前方一致確認 */
                if (nj_strncmp(regexp->fixed_string, target, fixed_string_len) != 0) {
                    /* 前方一致しないためマッチング失敗 */
                    return 0;
                }
                start += fixed_string_len;
            } else {
                /* 固定文字列から始まるパターンの場合はまず固定文字列探索 */
                fixed_match_pos = string_search(start, regexp->fixed_string);
                if (fixed_match_pos < 0) {
                    /* 固定文字列がマッチしないので、パターンにもマッチしない */
                    return 0;
                }
                start += (fixed_match_pos + fixed_string_len);
            }
        }

        /* DFAを初期状態にする */
        state = &(regexp->dfa.dstate[0]);
        max_match = NULL;
        pchar = start;

        /* DFAが遷移できる限り繰り返す */
        while (state != NULL) {
            /* もし終了状態であれば場所を記録しておく
               結果として、最も長くパターンにマッチした部分が記録される */
            if (state->accepted != 0) {
                max_match = pchar;
            }

            /* 文字列targetの末尾までマッチした */
            if (*pchar == NJ_CHAR_NUL) {
                break;
            }

            /* DFAを状態遷移させる */
            if (state->visited == 0) {
                ret = next_dstate_on_the_fly(regexp, state, &temp_state, pchar);
                if (ret < 0) {
                    return ret;
                } else if (ret == 0) {
                    /* 遷移先なし */
                    state = NULL;
                } else {
                    state = &temp_state;
                }
            } else {
                state = next_dstate(regexp, state, pchar);
            }
            pchar += NJ_CHAR_LEN(pchar);
        }

        /* パターンマッチが成功していればリターンする
           ただし、空文字列にマッチした場合は、リターンしない */
        if ((max_match != NULL) &&
            ((max_match != start) || (fixed_string_len > 0))) {
            if (is_anchor_end != 0) {
                if (pchar == max_match) {
                    /* 末尾のアンカー付きのため、
                       判定文字列の末尾までマッチしている場合のみ成功とする */
                    return 1;
                }
            } else {
                return 1;
            }
        }

        if (is_anchor_head != 0) {
            /* 先頭のアンカー付きのため、文字列をずらしての確認不要 */
            break;
        }

        if (fixed_string_len > 0) {
            /* 固定文字列ありの場合、前回マッチした位置の
               次の文字から再度文字列探索を行う */
            start = (start - fixed_string_len + 1);
        } else {
            start++;
        }
    }

    /* パターンマッチに失敗 */
    return 0;
}

