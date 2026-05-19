#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nj_lib.h"
#include "wfc_lib.h"
#include "wfc_common.h"
// #include "wex_handwrite.h"
// #include "wex_lib.h"

#define CHAR_NULL       0x00
#define CHAR_TAB        0x09
#define CHAR_LF         0x0a
#define CHAR_CR         0x0d
#define CHAR_COM        0x3B

int main(int argc, char* argv[]) {
    WFC_UINT8 *wfc;
    WFC_DIC_SET_OPTION dicset_option;
    WFC_STATE state;
    WFC_INT16 ret, i, kouho_cnt;
    WFC_UINT8 candidate[NJ_MAX_CANDIDATE][(NJ_MAX_LEN + NJ_TERM_LEN) * 6];
    WFC_UINT8 buf[1024];
    WFC_CONVERSION_OPTION conv_option;

    /* 情報取得 */
    wfc = wfc_get_info(WFC_CHAR_TYPE_UTF8, WFC_INFO_OP_NORMAL, NULL);
    if (wfc == NULL) {
        return 0;
    }
    
    /* 初期化 */
    ret = wfc_init(wfc);
    if (ret < 0) {
        return ret;
    }

    // wex_handwrite_init(wfc);

    /* 状況取得 */
    ret = wfc_get_state(wfc, &state);
    if (ret < 0) {
        return ret;
    }

    /* 状況設定 */
    ret = wfc_set_state(wfc, &state);
    if (ret < 0) {
        return ret;
    }
    printf("----------------初期化·完了---------------------\n");

    /* 辞書ロード */
    memset(&dicset_option, 0x00, sizeof(dicset_option));
    dicset_option.input_type = WFC_INPUT_TYPE_NORMAL;

    ret = wfc_load_dic_set(wfc, (WFC_UINT8*)"./conf/JA.conf", WFC_CONF_TYPE_FILE, 0, &dicset_option);
    if (ret < 0) {
        return ret;
    }
    // wex_handwrite_set_wildcard(wfc, WEX_LANGUAGE_JA, NULL);
    
    // wex_handwrite_set_range(wfc, WEX_LANGUAGE_JA, (WFC_UINT8*)"./dic/JA/HW_REC_JP.bin");

    ret = wfc_set_active_dic_set(wfc, 0);
    if (ret < 0) {
        return ret;
    }
    printf("----------------辞書セット·完了------------------\n");

    /* メイン処理 */
    printf("---------------------INPUT----------------------\n");
    
    while(fgets((char*)buf, sizeof(buf), stdin) != NULL) {
        
        /* 改行除去 */
        size_t len = strlen((const char*)buf);
        if (len > 0 && buf[len - 1] == CHAR_LF) buf[--len] = CHAR_NULL;
        if (len > 0 && buf[len - 1] == CHAR_CR) buf[--len] = CHAR_NULL;
        if (buf[0] == CHAR_COM || buf[0] == CHAR_NULL) continue;

        /* 終了コマンド */
        if (strcmp((const char*)buf, "quit") == 0)
            break;

        /* 変換 */
        wfc_set_input(wfc, buf);

        memset(&conv_option, 0x00, sizeof(conv_option));
        conv_option.stroke_max  = WFC_MAX_LEN;
        conv_option.option_mode = NJ_DEFAULT_MODE | NJ_CONTROL_CONV_ON;

        ret = wfc_get_conversion(wfc, WFC_MODE_PREDICTION, &conv_option);
        if (ret < 0) {
            return ret;
        }

        /* 候補出力 */
        kouho_cnt = 0;
        memset(candidate, 0x00, sizeof(candidate));
        for (i = 0; i < NJ_MAX_CANDIDATE; i++) {
            if (wfc_get_string(wfc, 0, i, candidate[i], sizeof(candidate[i])) <= 0) 
                break;
            kouho_cnt++;
        }

        printf("%d", kouho_cnt);
        for (i = 0; i < kouho_cnt; i++)
            printf("\t%s", candidate[i]);
        printf("\n");
        fflush(stdout);

        wfc_init(wfc);
    }

    /* 終了 */
    wfc_destroy(wfc);
    return ret;
}