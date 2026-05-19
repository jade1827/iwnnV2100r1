/**
 * @file
 *  [拡張]フィルタリング関数
 *
 *   フィルタリング処理を実現するためのフィルタリング関数群
 *
 * @author
 * (C) OMRON DIGITAL CO., Ltd. 2008-2025 All Rights Reserved
 */
#include "ex_filter.h"

/**
 * 辞書引きフィルタリング インターフェース
 *
 * @param[in]     iwnn     : iWnn内部情報(通常は参照のみ)
 * @param[in,out] message  : iWnn←→フィルタリング関数間でやり取りする情報
 *
 * @retval 1 使用
 * @retval 0 未使用
 *
 */
NJ_EXTERN NJ_INT16 njex_phase1_filter(NJ_CLASS * iwnn, NJ_PHASE1_FILTER_MESSAGE *message)
{

    return 1;
}

/**
 * 候補フィルタリング インターフェース
 *
 * @param[in]     iwnn     : iWnn内部情報(通常は参照のみ)
 * @param[in,out] message  : iWnn←→フィルタリング関数間でやり取りする情報
 *
 * @retval 1 使用
 * @retval 0 未使用
 *
 */
NJ_EXTERN NJ_INT16 njex_phase2_filter(NJ_CLASS * iwnn, NJ_PHASE2_FILTER_MESSAGE *message)
{

    return 1;
}

/**
 * 統合辞書フィルタリング インターフェース
 *
 * @param[in]     iwnn     : iWnn内部情報(通常は参照のみ)
 * @param[in,out] message  : iWnn←→フィルタリング関数間でやり取りする情報
 *
 * @retval 1 使用
 * @retval 0 未使用
 *
 */
NJ_EXTERN NJ_INT16 njex_phase3_filter(NJ_CLASS * iwnn, NJ_PHASE3_FILTER_MESSAGE *message)
{

    return 1;
}

/**
 * njex_get_phase1_filter_func 関数ポインタ取得
 *
 * @param[in]  ptr : 対象のオブジェクタポインタ
 *
 * @retval >=0 関数ポインタ
 */
NJ_EXTERN NJ_PHASE1_FILTER_IF njex_get_phase1_filter_func(void *ptr) {
    return (NJ_PHASE1_FILTER_IF)ptr;
}

/**
 * njex_get_phase2_filter_func 関数ポインタ取得
 *
 * @param[in]  ptr : 対象のオブジェクタポインタ
 *
 * @retval >=0 関数ポインタ
 */
NJ_EXTERN NJ_PHASE2_FILTER_IF njex_get_phase2_filter_func(void *ptr) {
    return (NJ_PHASE2_FILTER_IF)ptr;
}

/**
 * njex_get_phase3_filter_func 関数ポインタ取得
 *
 * @param[in]  ptr : 対象のオブジェクタポインタ
 *
 * @retval >=0 関数ポインタ
 */
NJ_EXTERN NJ_PHASE3_FILTER_IF njex_get_phase3_filter_func(void *ptr) {
    return (NJ_PHASE3_FILTER_IF)ptr;
}
