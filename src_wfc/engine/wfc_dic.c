/***********************************************************
  (C) OMRON DIGITAL CO., Ltd. 2016-2026 All Rights Reserved
 ***********************************************************/

/***********************************************************/
/**
 *  @file   wfc_dic.c
 *
 *  @brief  Wnn Framework Core 辞書設定系処理
 *
 */
/***********************************************************/

#include <sys/stat.h>
#include <sys/types.h>
#ifdef WIN32
#include <direct.h>
#endif /* WIN32 */
#include <errno.h>

#include "wfc_lib.h"
#include "wfc_common.h"
#include "nj_dic.h"


/****************************************************************************/
/*                              DEFINE定義                                  */
/****************************************************************************/
/** 設定情報ファイルキー */
#define WFC_NAME_DIC_CONF    "[DIC_CONF]"    /**< 辞書設定 */

/** 作成辞書タイプ定義 */
#define WFC_CREATE_DIC_USER         0    /**< ユーザ辞書          */
#define WFC_CREATE_DIC_LEARN        2    /**< 学習辞書            */
#define WFC_CREATE_DIC_USER_ADD     3    /**< ユーザ辞書:付加情報 */
#define WFC_CREATE_DIC_LEARN_ADD    4    /**< 学習辞書:付加情報   */
#define WFC_CREATE_DIC_LEARN_UNIQ        5    /**< 学習辞書(uniq) */
#define WFC_CREATE_DIC_LEARN_UNIQ_ADD    6    /**< 学習辞書(uniq):付加情報 */

/** ソート時スタックサイズ */
#define WFC_SORT_STACK_SIZE         8    /**< [log2(WFC_MAX_CHARSET)]より大きい整数 */

/** 設定情報ファイル読み込みバッファサイズ */
#define WFC_CONF_BUFFER_SIZE     1024

/** 設定情報ファイル最大読み込み行数 */
#define WFC_CONF_MAX_LINE_NUM     255


/****************************************************************************/
/*                              構造体定義                                  */
/****************************************************************************/


/****************************************************************************/
/*                          プロトタイプ宣言(内部関数宣言群)                */
/****************************************************************************/
/** 空きDicsetInfo領域取得関数 */
static WFC_DIC_SET_INFO* wfc_i_find_free_dicsetinfo(WFC_CLASS *wfc);

/** 辞書設定ファイル内容分割処理関数 */
static WFC_INT16 wfc_i_dicconf_read(WFC_UINT8 *buf, WFC_DICCONF_INFO *dicconf, WFC_LOAD_INFO *load_info);

/** ルートパス追加処理 */
static WFC_INT16 wfc_i_set_root_path(WFC_LOAD_INFO *load_info, WFC_UINT8 root_path_index, WFC_UINT8 *from_path_str, WFC_UINT8 *to_path_str);

/** 辞書ロード関数 */
static WFC_INT16 wfc_i_load_dictionary(WFC_CLASS *wfc, WFC_DIC_SET_INFO *dicsetinfo, WFC_DICCONF_INFO *confinfo, WFC_UINT8 diccnt);

/** 指定ファイル使用関数 */
static WFC_UINT8* wfc_i_use_file(WFC_CLASS *wfc, WFC_UINT8 *filename);

/** ファイルロード情報追加関数 */
static WFC_VOID wfc_i_add_file(WFC_CLASS *wfc, WFC_UINT8 *filename, WFC_UINT8 *fileaddr, WFC_UINT8 filetype);

/** 指定ファイル不使用関数 */
static WFC_VOID wfc_i_unused_file(WFC_CLASS *wfc, WFC_UINT8 *fileaddr);

/** ファイル解放関数 */
static WFC_VOID wfc_i_free_file(WFC_CLASS *wfc);

/** ファイルロード情報 存在確認関数 */
static WFC_INT16 wfc_i_exists_handle(WFC_CLASS *wfc, WFC_UINT8 *dic_handle);

/** 辞書セーブ関数 */
static WFC_INT16 wfc_i_save_dictionary(WFC_CLASS *wfc, WFC_DIC_SET_INFO *dicsetinfo, WFC_UINT8 mkdir);

/** あいまい文字セットソート関数 */
static WFC_VOID wfc_i_sort_charset(NJ_CHARSET *charset);

/** 辞書引きフィルター */
static WFC_INT16 wfc_i_phase1_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message);

/** 統合辞書フィルター */
static WFC_INT16 wfc_i_phase3_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message);


/****************************************************************************/
/*                            公開関数                                      */
/****************************************************************************/
/**
 * @brief 辞書セット設定 読込API
 *
 * <b>処理内容</b>
 *  - 指定辞書セット(dic_set_num)のロード処理を行う。
 *
 * @param[in,out]    *wfc_class       WFC_CLASS領域のポインタ
 * @param[in]        *conf_file       confファイルのポインタ
 * @param[in]        conf_type        confタイプ
 *                                      WFC_CONF_TYPE_FILE   : ファイル
 *                                      WFC_CONF_TYPE_MEMORY : メモリ
 * @param[in]        dic_set_num      辞書セット番号
 * @param[in]        *dic_set_option  辞書セットオプション情報のポインタ
 *
 * @retval    >=0    辞書ロード数
 * @retval    <0     異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_load_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 *conf_file, WFC_UINT8 conf_type, WFC_UINT8 dic_set_num, WFC_DIC_SET_OPTION *dic_set_option) {
    WFC_CLASS        *wfc;               /* WFC_CLASS領域                              */
    WFC_DIC_SET_INFO *dicsetinfo;        /* 辞書セット情報 領域                        */
    WFC_FILE         *fp;                /* ファイルポインタ                           */
    WFC_UINT8        *confline;          /* 辞書読み込み設定情報（１行）               */
    WFC_DICCONF_INFO confinfo;           /* 辞書読み込み設定情報                       */
    WFC_UINT8        *conf_file_save;    /* confファイルのポインタ保持用               */
    WFC_INT32        length;             /* 文字列長                                   */
    WFC_INT16        ret = 0;            /* 内部関数戻り値                             */
    WFC_INT16        diccnt;             /* 辞書ロード数                               */
    WFC_UINT16       i, line_cnt;        /* ループ変数                                 */
    WFC_UINT8        buf[WFC_CONF_BUFFER_SIZE];
                                         /* 設定情報バッファ                           */
#ifdef WFC_DEMO
    WFC_UINT8        *pdicname;          /* 辞書ファイル名格納用バッファポインタ       */
    WFC_UINT8        *pexareaname1;      /* 拡張情報１ファイル名格納用バッファポインタ */
    WFC_UINT8        *pexareaname2;      /* 拡張情報２ファイル名格納用バッファポインタ */
    WFC_UINT8        *pexareaname3;      /* 拡張情報３ファイル名格納用バッファポインタ */
    WFC_UINT8        *pexareaname4;      /* 拡張情報４ファイル名格納用バッファポインタ */
    WFC_UINT8        *paddinfo1;         /* 付加情報１ファイル名格納用バッファポインタ */
    WFC_UINT8        *paddinfo2;         /* 付加情報２ファイル名格納用バッファポインタ */
    WFC_FILE         *fp_dicconf;        /* ファイルポインタ                           */
    WFC_UINT8        filename[256];      /* ファイル名格納用バッファ                   */
    WFC_UINT8        result[3];          /* 辞書ロード結果文字列格納用バッファ         */
#endif /* WFC_DEMO */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (conf_file == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_CONF);
    }
    if (dic_set_num == WFC_DIC_SET_TYPE_NONE) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }
    if (dic_set_option == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_DIC_SET_OPTION);
    }

    /* 連文節変換候補複数取得制限のエラーチェック */
    if (dic_set_option->limit_renbun_cand_flg > WFC_LIMIT_RENBUN_CANDIDATE_ON) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LIMIT_RENBUN_CAND);
    }

    if (dic_set_option->limit_renbun_cand_flg == WFC_LIMIT_RENBUN_CANDIDATE_ON) {
        for (i = 0; i < WFC_LIMIT_RENBUN_CAND_SET_NUM; i++) {
            if (dic_set_option->limit_renbun_cand_set[i].limit_input_stroke_len > 0) {
                /* 制限基準値が昇順になっているか */
                if ((i != 0) &&
                    (dic_set_option->limit_renbun_cand_set[i - 1].limit_input_stroke_len >=
                     dic_set_option->limit_renbun_cand_set[i].limit_input_stroke_len)) {
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LIMIT_RENBUN_CAND);
                }

                /* 連文節変換候補複数取得候補数の範囲チェック */
                if (!((dic_set_option->limit_renbun_cand_set[i].limit_max_renbun_cand >= 1) &&
                      (dic_set_option->limit_renbun_cand_set[i].limit_max_renbun_cand <= NJ_MAX_RENBUN_CANDIDATE))) {
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LIMIT_RENBUN_CAND);
                }

                /* 作業用最大変換文節数の範囲チェック */
                if (!((dic_set_option->limit_renbun_cand_set[i].limit_max_work_phrase >= 2) &&
                      (dic_set_option->limit_renbun_cand_set[i].limit_max_work_phrase <= NJC_MAX_WORK_PHRASE))) {
                    return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LIMIT_RENBUN_CAND);
                }
            }
        }
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 辞書セット情報のロード状況確認 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo != NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 指定辞書セットのロード領域取得 */
    dicsetinfo = wfc_i_find_free_dicsetinfo(wfc);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_DICSET_NO_FREE_AREA);
    }

    /* 辞書情報初期化 */
    wfc_sys_memset(dicsetinfo->dicprops, 0x00, (sizeof(WFC_DIC_PROP) * NJ_MAX_DIC));
    dicsetinfo->category_handle = NULL;

    /* 辞書セット番号、辞書セットオプション設定 */
    dicsetinfo->dic_set_num = dic_set_num;
    dicsetinfo->dic_set_option = *dic_set_option;

    /* 設定情報を読み込む */
    fp = NULL;
    conf_file_save = NULL;
    if (conf_type == WFC_CONF_TYPE_FILE) {
        /* 設定情報をファイルから読み込む場合 */
        /* 設定ファイルをオープン */
        if (wfc_sys_fopen(&fp, conf_file, (WFC_UINT8 *)"rt") == NULL) {
            dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_OPEN);
        }

        /* 設定ファイルを１行だけ読み込む */
        if (wfc_sys_fgets(buf, sizeof(buf), fp) == NULL) {
            wfc_sys_fclose(fp);
            dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ);
        }
        length = wfc_sys_strlen(buf);
        if (length <= 0) {
            wfc_sys_fclose(fp);
            dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
            return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ);
        }
        buf[length - 1] = '\0';
    } else {
        /* 設定情報をメモリから読み込む場合 */
        /* 設定情報のメモリを１行だけ読み込む */
        conf_file_save = conf_file;
        i = 0;
        while (*conf_file_save != 0) {
            if (*conf_file_save == (WFC_UINT8)'\n') {
                conf_file_save++;
                break;
            }
            conf_file_save++;
            i++;
            if (i >= WFC_CONF_BUFFER_SIZE) {
                /* 例外時のエラーチェック追加 */
                return WFC_SET_ERR_CODE(WFC_ERR_FAILED_FILE_READ);
            }
        }
        wfc_sys_strncpy(buf, conf_file, i);
        buf[i] = 0;
    }

    /* フォーマットのチェックを行う */
    if (wfc_sys_strcmp(buf, (WFC_UINT8*)WFC_NAME_DIC_CONF) != 0) {
        if (fp != NULL) {
            wfc_sys_fclose(fp);
        }
        dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF);
    }

#ifdef WFC_DEMO
    /* 辞書ロード内容情報ファイルオープン */
    fp_dicconf = wfc_sys_fopen(&fp_dicconf, (WFC_UINT8*)WFC_LOAD_DICINFO_FNAME, (WFC_UINT8*)"wt");

    /* エンジンのバージョン情報を出力する */
    wfc_sys_sprintf(buf, (WFC_UINT8*)";;;\n; \n");
    wfc_sys_fwrite(buf, wfc_sys_strlen(buf), 1, fp_dicconf);
    wfc_sys_sprintf(buf, (WFC_UINT8*)"; %s\n", NJ_VERSION);
    wfc_sys_fwrite(buf, wfc_sys_strlen(buf), 1, fp_dicconf);
    wfc_sys_sprintf(buf, (WFC_UINT8*)"; %s\n", WFC_VERSION);
    wfc_sys_fwrite(buf, wfc_sys_strlen(buf), 1, fp_dicconf);
    wfc_sys_sprintf(buf, (WFC_UINT8*)"; \n;;;\n");
    wfc_sys_fwrite(buf, wfc_sys_strlen(buf), 1, fp_dicconf);
#endif /* WFC_DEMO */

    /* ファイルの内容を一行づつ読み込む */
    diccnt = 0;
    for (line_cnt = 0; line_cnt < WFC_CONF_MAX_LINE_NUM; line_cnt++) {
        if (conf_type == WFC_CONF_TYPE_FILE) {
            /* 設定情報をファイルから読み込む場合 */
            if (wfc_sys_fgets(buf, sizeof(buf), fp) == NULL) {
                break;
            } else {
                length = wfc_sys_strlen(buf);
                if (length > 0) {
                    buf[length - 1] = '\0';
                }
            }
        } else {
            /* 設定情報をメモリから読み込む場合 */
            if (*conf_file_save == 0) {
                break;
            }
            confline = conf_file_save;
            i = 0;
            while (*conf_file_save != 0) {
                if (*conf_file_save == (WFC_UINT8)'\n') {
                    conf_file_save++;
                    break;
                }
                conf_file_save++;
                i++;
                if (i >= WFC_CONF_BUFFER_SIZE) {
                    /* 例外時のエラーチェック追加 */
                    break;
                }
            }
            if (i >= WFC_CONF_BUFFER_SIZE) {
                /* 例外時のエラーチェック追加 */
                continue;
            }
            wfc_sys_strncpy(buf, confline, i);
            buf[i] = 0;
        }

        /* コメント行は無視する */
        if (buf[0] == ';') {
            continue;
        }
        if (wfc_sys_strlen(buf) == 0) {
            continue;
        }

        /* 辞書設定情報を読み込む */
        wfc_sys_memset(&confinfo, 0x00, sizeof(confinfo));
        ret = wfc_i_dicconf_read(buf, &confinfo, &(wfc->load_info));
        if (ret < 0) {
            if (fp != NULL) {
                wfc_sys_fclose(fp);
            }
#ifdef WFC_DEMO
            if (fp_dicconf != NULL) {
                wfc_sys_fclose(fp_dicconf);
            }
#endif /* WFC_DEMO */

            wfc_free_dic_set(wfc_class, dic_set_num);
            dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
            return ret;
        }

        /* 辞書データロード */
        ret = wfc_i_load_dictionary(wfc, dicsetinfo, &confinfo, (WFC_UINT8)diccnt);
#ifdef WFC_DEMO
        /* 辞書ロード内容情報ファイルに書き込み */
        if (fp_dicconf != NULL) {
            wfc_sys_sprintf(filename, (WFC_UINT8*)"NULL");

            /* 辞書ロード結果の出力設定 */
            if (ret < 0) {
                wfc_sys_strcpy(result, (WFC_UINT8 *)"NG");
            } else {
                wfc_sys_strcpy(result, (WFC_UINT8 *)"OK");
            }
            /* 辞書ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.dicname) > 0) {
                pdicname = confinfo.dicname;
            } else {
                pdicname = filename;
            }
            /* 拡張領域１ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.exareaname1) > 0) {
                pexareaname1 = confinfo.exareaname1;
            } else {
                pexareaname1 = filename;
            }
            /* 拡張領域２ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.exareaname2) > 0) {
                pexareaname2 = confinfo.exareaname2;
            } else {
                pexareaname2 = filename;
            }
            /* 拡張領域３ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.exareaname3) > 0) {
                pexareaname3 = confinfo.exareaname3;
            } else {
                pexareaname3 = filename;
            }
            /* 拡張領域４ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.exareaname4) > 0) {
                pexareaname4 = confinfo.exareaname4;
            } else {
                pexareaname4 = filename;
            }
            /* 付加情報１ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.addinfo1) > 0) {
                paddinfo1 = confinfo.addinfo1;
            } else {
                paddinfo1 = filename;
            }
            /* 付加情報２ファイル名の出力設定 */
            if (wfc_sys_strlen(confinfo.addinfo2) > 0) {
                paddinfo2 = confinfo.addinfo2;
            } else {
                paddinfo2 = filename;
            }

            /* 出力情報を設定 */
            wfc_sys_sprintf(buf, (WFC_UINT8*)"%s %s %s %s %s %s %s %s %d %d %d %d %d %d %d %d %d\n",
                                result, pdicname, pexareaname1, pexareaname2, pexareaname3, pexareaname4, paddinfo1, paddinfo2,
                                confinfo.h_freq_high, confinfo.h_freq_base,
                                confinfo.y_freq_high, confinfo.y_freq_base,
                                confinfo.m_freq_high, confinfo.m_freq_base,
                                confinfo.cache_flg, confinfo.startlen, confinfo.dictype);

            /* ファイル出力 */
            wfc_sys_fwrite(buf, wfc_sys_strlen(buf), 1, fp_dicconf);
        }
#endif /* WFC_DEMO */
        if (WFC_GET_ERR_CODE(ret) == WFC_ERR_TOO_LONG_PATH) {
            /* ファイルパス最大長を超える場合はエラーを返す */
            if (fp != NULL) {
                wfc_sys_fclose(fp);
            }
#ifdef WFC_DEMO
            if (fp_dicconf != NULL) {
                wfc_sys_fclose(fp_dicconf);
            }
#endif /* WFC_DEMO */

            wfc_free_dic_set(wfc_class, dic_set_num);
            dicsetinfo->dic_set_num = WFC_DIC_SET_TYPE_NONE;
            return ret;
        }
        if (ret <= 0) {
            continue;
        }
        switch (confinfo.dictype) {
        case WFC_DIC_TYPE_RULE_H:
        case WFC_DIC_TYPE_RULE_Y:
        case WFC_DIC_TYPE_RULE_M:
        case WFC_DIC_TYPE_PARSE:
        case WFC_DIC_TYPE_PAIR_LIST:
        case WFC_DIC_TYPE_CONNECTION:
        case WFC_DIC_TYPE_CATEGORY_RULE:
            break;
        default:
            diccnt++;
            break;
        }
    }
#ifdef WFC_DEMO
    /* ファイルクローズ */
    if (NULL != fp_dicconf) {
        wfc_sys_fclose(fp_dicconf);
    }
#endif /* WFC_DEMO */

    /* 分割辞書をロードした場合、声調文字の設定を行う */
    if (dicsetinfo->parse_dic_flg == 1) {
        for (i = 0; i < WFC_TONE_CHAR_LIST_SIZE; i++) {
            dicsetinfo->internal_tone_char[i] = WFC_CHAR_0 + (WFC_CHAR_CODE_DIFF * i);
        }
    }

    /* 設定情報ファイルクローズ */
    if (fp != NULL) {
        wfc_sys_fclose(fp);
        fp = NULL;
    }

    return diccnt;
}

/**
 * @brief 追加辞書設定API
 *
 * <b>処理内容</b>
 *  - 指定辞書セット(dic_set_num)にメモリ展開済みの辞書を追加する。
 *
 * @param[in,out]    *wfc_class              WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num             辞書セット番号
 * @param[in]        *additional_dic_info    追加辞書設定情報構造体のポインタ
 *
 * @retval    =0     追加完了
 * @retval    <0     異常
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_add_dictionary_to_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_ADDITIONAL_DIC_INFO *additional_dic_info) {
    WFC_CLASS *wfc;                      /* WFC_CLASS領域 */
    WFC_DIC_SET_INFO *dicsetinfo;        /* 辞書セット情報 領域 */
    NJ_DIC_INFO *add_dic_info = NULL;    /* 追加辞書情報 */
    WFC_INT16 ret;                       /* 関数戻り値 */
    WFC_UINT8 i;                         /* ループ処理用 */

    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    wfc = (WFC_CLASS *)wfc_class;

    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (additional_dic_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_DIC_INFO);
    }

    if (additional_dic_info->dic_handle == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_DIC_HANDLE);
    }

    ret = wfc_i_exists_handle(wfc, (WFC_UINT8*)(additional_dic_info->dic_handle));
    if (ret == 1) {
        /* 辞書設定情報ファイル(conf)で読み込んだ辞書のポインタと一致 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DIC_HANDLE);
    }

    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->dicset.dic[i].handle == NULL) {
            /* 空き領域 */
            add_dic_info = &(dicsetinfo->dicset.dic[i]);
            break;
        }
    }
    if (add_dic_info == NULL) {
        /* 空き領域なし */
        return WFC_SET_ERR_CODE(WFC_ERR_DIC_NO_FREE_AREA);
    }

    switch (additional_dic_info->type) {
    case WFC_ADD_DIC_SET_UBASE:
        /* 統合辞書 */

        ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, (NJ_DIC_HANDLE)(additional_dic_info->dic_handle), WFC_DIC_RESTORE_OFF, additional_dic_info->dic_size);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_CHECK_DIC);
        }

        add_dic_info->handle = (NJ_DIC_HANDLE)(additional_dic_info->dic_handle);
        add_dic_info->type = NJ_DIC_H_TYPE_NORMAL;

        for (i = 0; i < NJ_MAX_EXT_AREA; i++) {
            if (i == NJ_TYPE_EXT_AREA_DEFAULT) {
                add_dic_info->ext_area[i] = NULL;
            } else {
                ret = njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, (NJ_DIC_HANDLE)(additional_dic_info->dic_handle),
                                         additional_dic_info->dic_ext_area[i], additional_dic_info->ext_area_size[i], i);
                if (ret <= 0) {
                    add_dic_info->ext_area[i] = NULL;
                } else {
                    add_dic_info->ext_area[i] = additional_dic_info->dic_ext_area[i];
                }
            }
        }
        for (i = 0; i < NJ_MAX_ADDITIONAL_INFO; i++) {
            ret = njx_check_additional_info(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, (NJ_DIC_HANDLE)(additional_dic_info->dic_handle),
                                            additional_dic_info->dic_add_info[i], additional_dic_info->add_info_size[i]);
            if (ret <= 0) {
                add_dic_info->add_info[i] = NULL;
            } else {
                add_dic_info->add_info[i] = additional_dic_info->dic_add_info[i];
            }
        }
        if (additional_dic_info->cache_flg == 1) {
            add_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            add_dic_info->srhCache = NULL;
        }
        break;

    case WFC_ADD_DIC_SET_CUSTOM:
        /* カスタマイズ辞書 */

        ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, (NJ_DIC_HANDLE)(additional_dic_info->dic_handle), WFC_DIC_RESTORE_OFF, additional_dic_info->dic_size);
        if (ret < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_CHECK_DIC);
        }

        add_dic_info->handle = (NJ_DIC_HANDLE)(additional_dic_info->dic_handle);
        add_dic_info->type = NJ_DIC_H_TYPE_NORMAL;

        for (i = 0; i < NJ_MAX_EXT_AREA; i++) {
            add_dic_info->ext_area[i] = NULL;
        }
        for (i = 0; i < NJ_MAX_ADDITIONAL_INFO; i++) {
            add_dic_info->add_info[i] = NULL;
        }
        if (additional_dic_info->cache_flg == 1) {
            add_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            add_dic_info->srhCache = NULL;
        }
        break;

    case WFC_ADD_DIC_SET_EXGIJI:
        /* 擬似辞書 (カスタム擬似辞書を含む) */

        add_dic_info->handle = (NJ_DIC_HANDLE)(additional_dic_info->dic_handle);
        add_dic_info->type = NJ_DIC_H_TYPE_PROGRAM;

        for (i = 0; i < NJ_MAX_EXT_AREA; i++) {
            if (i == NJ_TYPE_EXT_AREA_DEFAULT) {
                add_dic_info->ext_area[i] = additional_dic_info->dic_ext_area[i];
            } else {
                add_dic_info->ext_area[i] = NULL;
            }
        }
        for (i = 0; i < NJ_MAX_ADDITIONAL_INFO; i++) {
            add_dic_info->add_info[i] = NULL;
        }
        add_dic_info->srhCache = NULL;
        break;

    default:
        /* 対象外 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TYPE);
    }

    add_dic_info->limit = additional_dic_info->startlen;
    add_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = additional_dic_info->h_freq_base;
    add_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = additional_dic_info->h_freq_high;
    add_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = additional_dic_info->y_freq_base;
    add_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = additional_dic_info->y_freq_high;
    add_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = additional_dic_info->m_freq_base;
    add_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = additional_dic_info->m_freq_high;

    return 0;
}


/**
 * @brief 追加辞書設定解除API
 *
 * <b>処理内容</b>
 *  - 指定辞書セット(dic_set_num)に追加したメモリ展開済みの辞書設定を解除する。
 *
 * @param[in,out]    *wfc_class     WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num    辞書セット番号
 * @param[in]        *dic_handle    設定を解除する辞書ハンドル & 擬似辞書関数ポインタ
 *
 * @retval    =0     解除完了
 * @retval    <0     異常
 *
 * @note
 *  -
 *
 */
WFC_EXTERN WFC_INT16 wfc_remove_dictionary_from_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_VOID *dic_handle) {
    WFC_CLASS *wfc;                         /* WFC_CLASS領域 */
    WFC_DIC_SET_INFO *dicsetinfo;           /* 辞書セット情報 領域 */
    NJ_DIC_INFO *remove_dic_info = NULL;    /* 設定解除辞書情報 */
    WFC_INT16 ret;                          /* 内部関数 戻り値 */
    WFC_UINT8 i;                            /* ループ処理用 */

    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    wfc = (WFC_CLASS *)wfc_class;

    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    if (dic_handle == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_NULL_DIC_HANDLE);
    }

    ret = wfc_i_exists_handle(wfc, (WFC_UINT8 *)dic_handle);
    if (ret == 1) {
        /* 辞書設定情報ファイル(conf)で読み込んだ辞書のポインタと一致 */
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DIC_HANDLE);
    }

    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)dic_handle) {
            /* 辞書ハンドル または 擬似辞書関数ポインタ と一致 */
            remove_dic_info = &(dicsetinfo->dicset.dic[i]);

            if (remove_dic_info->srhCache != NULL) {
                /* キャッシュ管理領域を解放 */
                wfc_sys_free(remove_dic_info->srhCache, wfc->func_allocator);
                remove_dic_info->srhCache = NULL;
            }

            /* 辞書情報を初期化 */
            wfc_sys_memset(remove_dic_info, 0x00, sizeof(NJ_DIC_INFO));
        }
    }
    if (remove_dic_info == NULL) {
        /* 存在しない */
        return WFC_SET_ERR_CODE(WFC_ERR_DIC_NO_FREE_AREA);
    }

    return 0;
}


/**
 * @brief 辞書セット設定 指定API
 *
 * <b>処理内容</b>
 *  - 利用する辞書セットの辞書設定等の設定を行う。
 *  - ただし、辞書セット設定にロードされている辞書セットのみ指定が可能である。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num   辞書セット番号
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_active_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */
    WFC_STATE        state;          /* 状況設定情報        */
    WFC_INT16        ret;            /* 内部関数戻り値      */
    WFC_UINT16       i;              /* ループ処理用        */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 使用辞書セットを指定する */
    wfc->dic_set_num = dic_set_num;
    wfc->connect_pre_cand = WFC_CONNECT_OFF;
    wfc->connect_learn = WFC_CONNECT_OFF;
    wfc->relation    = WFC_RELATION_OFF;

    /* 使用辞書セット設定の辞書セットをコピーする */
    NJ_SET_ENV(wfc->iwnn, dicsetinfo->dicset);

    wfc->search_info.dicset = dicsetinfo->dicset;

    /* 現在の状況設定情報を保持 */
    wfc_sys_memset(&state, 0x00, sizeof(state));
    ret = wfc_get_state(wfc_class, &state);

    if (ret < 0) {
        return ret;
    }

    /* エンジンのオプションを設定する */
    wfc->option.autoconv_cnt     = dicsetinfo->dic_set_option.autoconv_cnt;
    wfc->option.max_renbun_cand  = dicsetinfo->dic_set_option.max_renbun_cand;
    wfc->option.max_work_phrase  = dicsetinfo->dic_set_option.max_work_phrase;
    wfc->option.ext_mode         = dicsetinfo->dic_set_option.ext_mode;
    wfc->option.phase3_filter    = NULL;
    wfc->option.phase3_option    = NULL;
    wfc->option.phase2_filter    = NULL;
    wfc->option.phase2_option    = NULL;
    wfc->option.aip_work         = NULL;
    wfc->option.fep_work         = NULL;
    wfc->option.pcp_work         = NULL;
    wfc->option.ctrlconv_work    = NULL;
    wfc->option.smp_work         = NULL;
    wfc->option.conjugation_data = NULL;
    wfc->option.category_connection_data = dicsetinfo->category_handle;

    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_aip_giji_dic) {
            /* AI予測用擬似辞書の場合 */
            wfc->option.aip_work = (NJ_VOID*)wfc->aiwork;
        }

        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_fep_giji_dic) {
            /* 定型表現予測擬似辞書の場合 */
            wfc->option.fep_work = (NJ_VOID*)wfc->fep_work;
        }

        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_pcp_giji_dic) {
            /* 助詞補完予測擬似辞書の場合 */
            wfc->option.pcp_work = (NJ_VOID*)wfc->pcp_work;
        }

        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_ctrlconv_giji_dic) {
            /* 不自然な変換抑制擬似辞書の場合 */
            wfc->option.ctrlconv_work = (NJ_VOID *)wfc->ctrlconv_work;
        }

        if (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_smp_giji_dic) {
            /* 記号交じり予測擬似辞書の場合 */
            wfc->option.smp_work = (NJ_VOID*)wfc->smp_work;
        }
    }

    /* 特定の解析状況を保持 */
    if (dicsetinfo->dic_set_option.capitalize_flg == WFC_CAPITALIZE_ON) {
        /* 大文字小文字セット情報利用(キャピタライズ制御有)の場合 */
        wfc->info_option_id |= NJ_INFO_OP_SEARCH_SET_CAPITALIZE;
    }

    /* 特定の解析状況を保持 */
    if (dicsetinfo->parse_dic_flg == 1) {
        /* 分割用辞書ロード済みの場合 */
        wfc->info_option_id |= NJ_INFO_OP_SEARCH_SET_PARSE_DIC;
    }

    if (dicsetinfo->connection_dic_flg == 1) {
        /* 文字繋がり頻度辞書ロード済みの場合 */
        wfc->option.connection_dic_data = (NJ_VOID*)&(dicsetinfo->connection_dicset);
    } else {
        wfc->option.connection_dic_data = NULL;
    }

    if (dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_HANGUL_JAMO) {
        /* ハングル字母入力モード */
        wfc->option.phase1_filter = (NJ_VOID *)wfc_conv_hangul_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID *)wfc;
        wfc->option.phase3_filter = (NJ_VOID *)wfc_conv_hangul_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID *)wfc;
    } else if (dicsetinfo->parse_dic_flg == 1) {
        /* 分割用辞書ロード済みの場合 */
        wfc->option.phase1_filter = (NJ_VOID*)wfc_conv_parse_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID*)wfc;
        wfc->option.phase3_filter = (NJ_VOID*)wfc_conv_parse_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID*)wfc;
    } else if (dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_SEPARATE) {
        /* 区切り分割モード */
        wfc->option.phase1_filter = (NJ_VOID*)wfc_conv_separate_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID*)wfc;
        wfc->option.phase3_filter = (NJ_VOID*)wfc_conv_separate_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID*)wfc;
    } else if ((dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_COMPLETE_PRIORITY) ||
               (dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_QUICK)) {
        /* 完全一致優先またはクイックモード */
        wfc->option.phase1_filter = (NJ_VOID*)wfc_conv_comp_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID*)wfc;
        wfc->option.phase3_filter = (NJ_VOID*)wfc_conv_comp_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID*)wfc;
    } else if (dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_WUBI) {
        /* 五筆字型入力モード */
        wfc->option.phase1_filter = (NJ_VOID*)wfc_conv_wubi_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID*)wfc;
        wfc->option.phase3_filter = (NJ_VOID*)wfc_conv_wubi_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID*)wfc;
    } else if (dicsetinfo->dic_set_option.input_type == WFC_INPUT_TYPE_SWIPE) {
        /* スワイプ入力モード */
        wfc->option.phase1_filter = (NJ_VOID*)wfc_conv_swipe_filter_phase1;
        wfc->option.phase1_option = (NJ_VOID*)wfc;
        wfc->option.phase3_filter = (NJ_VOID*)wfc_conv_swipe_filter_phase3;
        wfc->option.phase3_option = (NJ_VOID*)wfc;
    } else {
        if ((wfc->handwrite_area.forward_filter1 != NULL) ||
            (wfc->handwrite_area.wildcard_filter1 != NULL) ||
            (dicsetinfo->dic_set_option.capitalize_flg == WFC_CAPITALIZE_ON)) {
            wfc->option.phase1_filter = (NJ_VOID*)wfc_i_phase1_filter;
            wfc->option.phase1_option = (NJ_VOID*)wfc;
        } else {
            wfc->option.phase1_filter = NULL;
            wfc->option.phase1_option = NULL;
        }

        if ((wfc->handwrite_area.forward_filter3 != NULL) ||
            (wfc->handwrite_area.wildcard_filter3 != NULL)) {
            wfc->option.phase3_filter = (NJ_VOID*)wfc_i_phase3_filter;
            wfc->option.phase3_option = (NJ_VOID*)wfc;
        }

        /* あいまい文字セット更新 */
        dicsetinfo->charset = dicsetinfo->search_charset;
    }

    /* エンジンを初期化 */
    ret = njx_init(&(wfc->iwnn), &(wfc->option));
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_INIT);
    }

    /* 保持した状況設定情報を設定 */
    ret = wfc_set_state(wfc_class, &state);
    if (ret < 0) {
        return ret;
    }

    /* 使用辞書セット情報を設定 */
    wfc->active_dic_set_info = dicsetinfo;

    /* iWnn取得情報モード設定 */
    wfc->iwnn.info_option_id = wfc->info_option_id;

    return 0;
}

/**
 * @brief 使用辞書設定 指定API
 *
 * <b>処理内容</b>
 *  - 辞書セット内の辞書のON/OFFを設定する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *use_flgs     辞書ON/OFF情報
 * @param[in]        use_flgs_cnt  use_flagsの配列数
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_use_dic(WFC_UINT8 *wfc_class, WFC_UINT8 *use_flgs, WFC_UINT8 use_flags_cnt) {
    WFC_CLASS *wfc;    /* WFC_CLASS領域 */
    WFC_UINT8 i;       /* ループ処理用 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (use_flgs == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_USE_FLAGS);
    }
    if (use_flags_cnt > NJ_MAX_DIC) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_USE_FLAGS_CNT);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 使用辞書セット情報の設定確認 */
    if (wfc->active_dic_set_info == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 辞書セットの設定 */
    wfc->iwnn.dic_set = wfc->active_dic_set_info->dicset;
    for (i = 0; i < use_flags_cnt; i++) {
        if (use_flgs[i] == 0) {
            wfc->iwnn.dic_set.dic[i].handle = NULL;
        }
    }

    wfc->search_info.dicset = wfc->iwnn.dic_set;

    /* 先頭にあるユーザ辞書、学習辞書、標準擬似候補辞書を検索 */
    wfc->active_dic_set_info->user_dic_idx = -1;
    wfc->active_dic_set_info->learn_dic_idx = -1;
    wfc->active_dic_set_info->learn_dic_uniq_idx = -1;
    wfc->active_dic_set_info->gijidic_idx = -1;
    for (i = 0; i < use_flags_cnt; i++) {
        if (use_flgs[i] == 0) {
            continue;
        }

        switch (wfc->active_dic_set_info->dicprops[i].dictype) {
        case WFC_DIC_TYPE_USER:
            if (wfc->active_dic_set_info->user_dic_idx < 0) {
                /* 先頭にあるユーザ辞書の情報を保存する */
                wfc->active_dic_set_info->user_dic_idx = i;
                wfc->active_dic_set_info->user_dic_type = WFC_DIC_TYPE_USER;
                wfc->active_dic_set_info->user_dic_size = NJ_USER_DIC_SIZE;
            }
            break;

        case WFC_DIC_TYPE_USER_ADD:
            if (wfc->active_dic_set_info->user_dic_idx < 0) {
                /* 先頭にあるユーザ辞書の情報を保存する */
                wfc->active_dic_set_info->user_dic_idx = i;
                wfc->active_dic_set_info->user_dic_type = WFC_DIC_TYPE_USER_ADD;
                wfc->active_dic_set_info->user_dic_size = NJ_USER2_DIC_SIZE;
            }
            break;

        case WFC_DIC_TYPE_LEARN:
            if (wfc->active_dic_set_info->learn_dic_idx < 0) {
                /* 先頭にある学習辞書の情報を保存する */
                wfc->active_dic_set_info->learn_dic_idx = i;
                wfc->active_dic_set_info->learn_dic_type = WFC_DIC_TYPE_LEARN;
                wfc->active_dic_set_info->learn_dic_size = WFC_LEARN_DIC_SIZE;
            }
            break;

        case WFC_DIC_TYPE_LEARN_ADD:
            if (wfc->active_dic_set_info->learn_dic_idx < 0) {
                /* 先頭にある学習辞書の情報を保存する */
                wfc->active_dic_set_info->learn_dic_idx = i;
                wfc->active_dic_set_info->learn_dic_type = WFC_DIC_TYPE_LEARN_ADD;
                wfc->active_dic_set_info->learn_dic_size = WFC_LEARN_DIC_ADD_SIZE;
            }
            break;

        case WFC_DIC_TYPE_LEARN_UNIQ:
            if (wfc->active_dic_set_info->learn_dic_uniq_idx < 0) {
                /* 先頭にある学習辞書の情報を保存する */
                wfc->active_dic_set_info->learn_dic_uniq_idx = i;
                wfc->active_dic_set_info->learn_dic_uniq_type = WFC_DIC_TYPE_LEARN_UNIQ;
                wfc->active_dic_set_info->learn_dic_uniq_size = WFC_LEARN_DIC_UNIQ_SIZE;
            }
            break;

        case WFC_DIC_TYPE_LEARN_UNIQ_ADD:
            if (wfc->active_dic_set_info->learn_dic_uniq_idx < 0) {
                /* 先頭にある学習辞書の情報を保存する */
                wfc->active_dic_set_info->learn_dic_uniq_idx = i;
                wfc->active_dic_set_info->learn_dic_uniq_type = WFC_DIC_TYPE_LEARN_UNIQ_ADD;
                wfc->active_dic_set_info->learn_dic_uniq_size = WFC_LEARN_DIC_UNIQ_ADD_SIZE;
            }
            break;

        case WFC_DIC_TYPE_EXGIJI:
            if (wfc->active_dic_set_info->gijidic_idx < 0) {
                /* 先頭にある標準擬似候補辞書の情報を保存する */
                wfc->active_dic_set_info->gijidic_idx = i;
            }
            break;

        default:
            break;
        }

        /* ユーザ辞書、学習辞書がどちらも見つかったらループを抜ける */
        if ((wfc->active_dic_set_info->user_dic_idx >= 0) &&
            (wfc->active_dic_set_info->learn_dic_idx >= 0) &&
            (wfc->active_dic_set_info->learn_dic_uniq_idx >= 0) &&
            (wfc->active_dic_set_info->gijidic_idx >= 0)) {
            break;
        }
    }

    return 0;
}

/**
 * @brief 辞書セット設定 保存API
 *
 * <b>処理内容</b>
 *  - 指定辞書セット(dic_set_num)の保存処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num   辞書セット番号
 * @param[in]        mkdir         フォルダ作成フラグ
 *                                   WFC_SAVE_MKDIR_OFF : フォルダ作成無効
 *                                   WFC_SAVE_MKDIR_ON  : フォルダ作成有効
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 * @note
 *  - メモリに展開されたユーザ辞書・学習辞書を
 *    辞書バイナリファイルとして出力、保存します。
 *
 */
WFC_EXTERN WFC_INT16 wfc_save_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 mkdir) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */
    WFC_INT16        ret;            /* 内部関数戻り値      */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    wfc->dic_set_num = dic_set_num;

    /* 辞書ファイル出力 */
    ret = wfc_i_save_dictionary(wfc, dicsetinfo, mkdir);

    return ret;
}


/**
 * @brief 辞書セット設定 解放API
 *
 * <b>処理内容</b>
 *  - 指定辞書セット(dic_set_num)のメモリ解放処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num   辞書セット番号
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_free_dic_set(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域      */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報領域 */
    WFC_UINT8        i, j;           /* ループ処理用       */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS *)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 指定辞書セットの辞書を解放する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        /* 辞書領域 */
        if (((dicsetinfo->dicset.dic[i].type == NJ_DIC_H_TYPE_NORMAL) || (dicsetinfo->dicset.dic[i].type == NJ_DIC_H_TYPE_ON_STORAGE)) &&
            (dicsetinfo->dicset.dic[i].handle != NULL)) {
            wfc_i_unused_file(wfc, dicsetinfo->dicset.dic[i].handle);
        }

        /* 拡張領域 */
        if (dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
            wfc_i_unused_file(wfc, (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT]);
        }
        if ((dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT] != NULL) &&
            (dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT] != (NJ_INT32 *)WFC_LEARNDIC_EXT_USED)) {
            wfc_i_unused_file(wfc, (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT]);
        }
        if (dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO] != NULL) {
            wfc_i_unused_file(wfc, (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO]);
        }
        if (dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT] != NULL) {
            wfc_i_unused_file(wfc, (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT]);
        }

        /* キャッシュ管理領域を解放 */
        if (dicsetinfo->dicset.dic[i].srhCache != NULL) {
            wfc_sys_free(dicsetinfo->dicset.dic[i].srhCache, wfc->func_allocator);
        }

        /* 付加情報領域 */
        for (j = 0; j < NJ_MAX_ADDITIONAL_INFO; j++) {
            if (dicsetinfo->dicset.dic[i].add_info[j] != NULL) {
                wfc_i_unused_file(wfc, (WFC_UINT8 *)dicsetinfo->dicset.dic[i].add_info[j]);
            }
        }

        /* 辞書設定を初期化 */
        dicsetinfo->dicset.dic[i].type                               = NJ_DIC_H_TYPE_NORMAL;
        dicsetinfo->dicset.dic[i].handle                             = NULL;
        dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        dicsetinfo->dicset.dic[i].add_info[0]                        = NULL;
        dicsetinfo->dicset.dic[i].add_info[1]                        = NULL;
        dicsetinfo->dicset.dic[i].srhCache                           = NULL;
    }

    /* ルール辞書 */
    for (i = 0; i < NJ_MODE_TYPE_MAX; i++) {
        if (dicsetinfo->dicset.rHandle[i] != NULL) {
            wfc_i_unused_file(wfc, dicsetinfo->dicset.rHandle[i]);
        }

        /* 辞書設定を初期化 */
        dicsetinfo->dicset.rHandle[i] = NULL;
    }

    /* 分割辞書セットの辞書を解放する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->parse_dicset.dic[i].handle != NULL) {
            wfc_i_unused_file(wfc, dicsetinfo->parse_dicset.dic[i].handle);
        }

        /* キャッシュ管理領域を解放 */
        if (dicsetinfo->parse_dicset.dic[i].srhCache != NULL) {
            wfc_sys_free(dicsetinfo->parse_dicset.dic[i].srhCache, wfc->func_allocator);
        }

        /* 辞書設定を初期化 */
        dicsetinfo->parse_dicset.dic[i].type                               = NJ_DIC_H_TYPE_NORMAL;
        dicsetinfo->parse_dicset.dic[i].handle                             = NULL;
        dicsetinfo->parse_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        dicsetinfo->parse_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        dicsetinfo->parse_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        dicsetinfo->parse_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        dicsetinfo->parse_dicset.dic[i].add_info[0]                        = NULL;
        dicsetinfo->parse_dicset.dic[i].add_info[1]                        = NULL;
        dicsetinfo->parse_dicset.dic[i].srhCache                           = NULL;
    }
    for (i = 0; i < NJ_MODE_TYPE_MAX; i++) {
        /* 辞書設定を初期化 */
        dicsetinfo->parse_dicset.rHandle[i] = NULL;
    }

    /* 文字繋がり辞書セットの辞書を解放する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->connection_dicset.dic[i].handle != NULL) {
            wfc_i_unused_file(wfc, dicsetinfo->connection_dicset.dic[i].handle);
        }
        /* キャッシュ管理領域は確保していない */
        /* 辞書設定を初期化 */
        dicsetinfo->connection_dicset.dic[i].type                               = NJ_DIC_H_TYPE_NORMAL;
        dicsetinfo->connection_dicset.dic[i].handle                             = NULL;
        dicsetinfo->connection_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        dicsetinfo->connection_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        dicsetinfo->connection_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        dicsetinfo->connection_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        dicsetinfo->connection_dicset.dic[i].add_info[0]                        = NULL;
        dicsetinfo->connection_dicset.dic[i].add_info[1]                        = NULL;
        dicsetinfo->connection_dicset.dic[i].srhCache                           = NULL;
    }
    for (i = 0; i < NJ_MODE_TYPE_MAX; i++) {
        /* 辞書設定を初期化 */
        dicsetinfo->connection_dicset.rHandle[i] = NULL;
    }

    /* 英字辞書セットの辞書を解放する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->alphabet_dicset.dic[i].handle != NULL) {
            wfc_i_unused_file(wfc, dicsetinfo->alphabet_dicset.dic[i].handle);
        }

        /* キャッシュ管理領域を解放 */
        if (dicsetinfo->alphabet_dicset.dic[i].srhCache != NULL) {
            wfc_sys_free(dicsetinfo->alphabet_dicset.dic[i].srhCache, wfc->func_allocator);
        }

        /* 辞書設定を初期化 */
        dicsetinfo->alphabet_dicset.dic[i].type                               = NJ_DIC_H_TYPE_NORMAL;
        dicsetinfo->alphabet_dicset.dic[i].handle                             = NULL;
        dicsetinfo->alphabet_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        dicsetinfo->alphabet_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        dicsetinfo->alphabet_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        dicsetinfo->alphabet_dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        dicsetinfo->alphabet_dicset.dic[i].add_info[0]                        = NULL;
        dicsetinfo->alphabet_dicset.dic[i].add_info[1]                        = NULL;
        dicsetinfo->alphabet_dicset.dic[i].srhCache                           = NULL;
    }
    for (i = 0; i < NJ_MODE_TYPE_MAX; i++) {
        /* 辞書設定を初期化 */
        dicsetinfo->alphabet_dicset.rHandle[i] = NULL;
    }

    /* カテゴリルール辞書 */
    if (dicsetinfo->category_handle != NULL) {
        wfc_i_unused_file(wfc, dicsetinfo->category_handle);

        /* 辞書設定を初期化 */
        dicsetinfo->category_handle = NULL;
    }

    /* ファイルを解放 */
    wfc_i_free_file(wfc);

    /* 辞書セット設定を初期化 */
    dicsetinfo->dic_set_num   = WFC_DIC_SET_TYPE_NONE;
    dicsetinfo->user_dic_idx  = -1;
    dicsetinfo->learn_dic_idx = -1;
    dicsetinfo->learn_dic_uniq_idx = -1;
    dicsetinfo->gijidic_idx = -1;
    for (i = 0; i < NJ_MAX_DIC; i++) {
        dicsetinfo->extarea_type[i] = 0;
    }
    dicsetinfo->parse_dic_flg = 0;
    dicsetinfo->pair_list_dic_flg = 0;
    dicsetinfo->connection_dic_flg = 0;
    dicsetinfo->alphabet_dic_cnt = 0;

    /* 使用辞書セットを初期化 */
    if (dic_set_num == wfc->dic_set_num) {
        NJ_SET_ENV(wfc->iwnn, dicsetinfo->dicset);
        wfc->active_dic_set_info = NULL;
    }

    return 0;
}


/**
 * @brief 辞書セット設定 ユーザプロファイルデータインポートAPI
 *
 * <b>処理内容</b>
 *  - ユーザプロファイルデータを読込み、頻度学習領域へのインポート処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *prof_file    ユーザプロファイルデータファイルのポインタ
 * @param[in]        hindo         インポートする頻度学習値リミット
 *
 * @retval    =1    正常(データインポート継続可能)
 * @retval    =0    正常(データインポート終了 or 頻度学習値データなし)
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_import_user_prof(WFC_UINT8 *wfc_class, WFC_UINT8 *prof_file, WFC_UINT8 hindo) {
    WFC_CLASS *wfc;         /* WFC_CLASS領域    */
    WFC_UINT8 *imp_data;    /* インポートデータ */
    WFC_INT32 ret;          /* 関数戻り値       */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (prof_file == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_PROF);
    }
    wfc = (WFC_CLASS *)wfc_class;

    imp_data = NULL;
    /* ユーザプロファイルデータを読み込む */
    ret = wfc_com_read_binary(wfc, prof_file, &imp_data);

    /* 読込み失敗 */
    if (ret < 0) {
        if (imp_data != NULL) {
            wfc_sys_free(imp_data, wfc->func_allocator);
        }
        return (WFC_INT16)ret;
    }

    /* ユーザプロファイルデータを辞書セットへインポートする */
    ret = njx_import_user_prof_data(&(wfc->iwnn), &(wfc->active_dic_set_info->dicset), &(wfc->prof_info), imp_data, hindo);

    /* ユーザプロファイルデータを破棄 */
    wfc_sys_free(imp_data, wfc->func_allocator);

    /* インポート失敗 */
    if (ret < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_IMPORT_USER_PROF_DATA);
    }

    return (WFC_INT16)ret;
}


/**
 * @brief 辞書セット設定 ユーザプロファイルデータエクスポートAPI
 *
 * <b>処理内容</b>
 *  - 頻度学習領域のデータをユーザプロファイルデータのフォーマットに基づきファイルへエクスポートへの処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *prof_file    ユーザプロファイルデータファイルのポインタ
 * @param[in]        hindo         エクスポートする頻度学習値リミット
 *
 * @retval    =1    正常
 * @retval    =0    正常(ユーザプロファイルデータなし)
 * @retval    <0    異常
 *
 * @note
 *  - 
 *
 */
WFC_EXTERN WFC_INT16 wfc_export_user_prof(WFC_UINT8 *wfc_class, WFC_UINT8 *prof_file, WFC_UINT8 hindo) {
    WFC_CLASS *wfc;         /* WFC_CLASS領域            */
    WFC_UINT8 *exp_data;    /* エクスポートデータ       */
    WFC_INT32 ret;          /* 関数戻り値               */
    WFC_INT32 exp_size;     /* エクスポートデータサイズ */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (prof_file == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_PROF);
    }

    /* ユーザプロファイルデータサイズを取得する */
    wfc = (WFC_CLASS*)wfc_class;
    exp_size = njx_get_user_prof_data_size(&(wfc->iwnn), &(wfc->active_dic_set_info->dicset), &(wfc->prof_info));
    /* 取得失敗 */
    if (exp_size < 0) {
        return WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_GET_USER_PROF_DATA_SIZE);
    }
    if (exp_size == 0) {
        return 0;
    }

    /* ユーザプロファイルデータのエクスポート領域を確保する */
    exp_data = wfc_sys_malloc(exp_size, wfc->func_allocator);

    /* 確保失敗 */
    if (exp_data == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC);
    }

    /* ユーザプロファイルデータをエクスポートする */
    ret = njx_export_user_prof_data(&(wfc->iwnn), &(wfc->active_dic_set_info->dicset), &(wfc->prof_info), exp_data, exp_size, hindo);

    /* エクスポート成功 */
    if (ret >= 0) {
        /* ユーザプロファイルデータをファイルへ出力する */
        ret = wfc_com_write_binary(prof_file, exp_data, exp_size, WFC_SAVE_MKDIR_OFF);
        if (ret == 0) {
            ret = 1;
        }
    } else {
        /* エクスポート失敗 */
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_EXPORT_USER_PROF_DATA);
    }

    /* ユーザプロファイルデータのエクスポート領域を解放する */
    wfc_sys_free(exp_data, wfc->func_allocator);

    return (WFC_INT16)ret;
}


/**
 * @brief 曖昧検索文字セット・ファジー文字セット設定関数
 *
 * <b>処理内容</b>
 *  - 曖昧検索文字セット・ファジー文字セットを設定する。
 *
 * @param[in,out]    *wfc_class       WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num      辞書セット番号
 * @param[in]        *pcharset        曖昧検索文字セットのポインタ
 * @param[in]        charset_count    曖昧検索文字セット数
 * @param[in]        *pinitials_set     声母ファジーピンインセット
 * @param[in]        initials_set_count 声母ファジーピンインセット数
 * @param[in]        *pfinals_set       韻母ファジーピンインセット
 * @param[in]        finals_set_count   韻母ファジーピンインセット数
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_flexible_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num,
                                             WFC_CHARSET *pcharset, WFC_UINT16 charset_count,
                                             WFC_FUZZYSET *pinitials_set, WFC_UINT16 initials_set_count,
                                             WFC_FUZZYSET *pfinals_set, WFC_UINT16 finals_set_count) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */
    WFC_UINT16       i, j;           /* ループカウンタ      */
    WFC_INT16 first_pos, second_pos; /* ファジーの位置      */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (charset_count > NJ_MAX_CHARSET) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_CHARSET_CNT);
    }
    if (initials_set_count > WFC_MAX_FUZZYSET) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_INITIALSET_CNT);
    }
    if (finals_set_count > WFC_MAX_FUZZYSET) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FINALSET_CNT);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 曖昧検索文字セットを設定する */
    if (pcharset != NULL) {
        /* 曖昧検索文字を設定する */
        for (i = 0; i < charset_count; i++) {
            dicsetinfo->charset.from[i] = (NJ_CHAR*)(pcharset->from);
            dicsetinfo->charset.to[i]   = (NJ_CHAR*)(pcharset->to);

            if ((i != 0) && (wfc_sys_nj_strcmp(dicsetinfo->charset.from[i], dicsetinfo->charset.from[i - 1]) < 0)) {
                /* from が文字コード順でない場合、エラー */
                return WFC_SET_ERR_CODE(WFC_ERR_NOT_ALIGNED_CHARSET);
            }

            pcharset++;
        }
        dicsetinfo->charset.charset_count = charset_count;
    } else {
        wfc_sys_memset(&(dicsetinfo->charset), 0x00, sizeof(dicsetinfo->charset));
    }
    /* 分割時検索用あいまい文字セットにコピーする */
    dicsetinfo->search_charset = dicsetinfo->charset;

    /* 声母ファジーセットを設定する */
    if (pinitials_set != NULL) {
        /* 声母ファジー文字を設定する */
        for (i = 0; i < initials_set_count; i++) {
            if (wfc_sys_nj_strcmp((WFC_CHAR*)(pinitials_set->first), (WFC_CHAR*)(pinitials_set->second)) > 0) {
                /* first < second でない場合、エラー */
                return WFC_SET_ERR_CODE(WFC_ERR_NOT_ALIGNED_INITIALS_SET);
            }

            dicsetinfo->initials_fuzzyset.first[i]      = (WFC_CHAR*)(pinitials_set->first);
            dicsetinfo->initials_fuzzyset.first_len[i]  = (WFC_UINT8)(wfc_sys_nj_strlen(dicsetinfo->initials_fuzzyset.first[i]));
            dicsetinfo->initials_fuzzyset.second[i]     = (WFC_CHAR*)(pinitials_set->second);
            dicsetinfo->initials_fuzzyset.second_len[i] = (WFC_UINT8)(wfc_sys_nj_strlen(dicsetinfo->initials_fuzzyset.second[i]));
            dicsetinfo->initials_fuzzyset.use_flg[i]    = pinitials_set->use_flg;

            /* あいまい文字セットに含まれる文字であれば、分割時検索用あいまい文字セットに追加する*/
            if (dicsetinfo->search_charset.charset_count < (NJ_MAX_CHARSET - 1)) {
                first_pos  = -1;
                second_pos = -1;
                for (j = 0; j < charset_count; j++) {
                    if (wfc_sys_nj_strcmp(dicsetinfo->search_charset.to[j], dicsetinfo->initials_fuzzyset.first[i]) == 0) {
                        first_pos = j;
                    }
                    if (wfc_sys_nj_strcmp(dicsetinfo->search_charset.to[j], dicsetinfo->initials_fuzzyset.second[i]) == 0) {
                        second_pos = j;
                    }
                }

                if ((first_pos >= 0) && (second_pos >= 0)) {
                    dicsetinfo->search_charset.from[dicsetinfo->search_charset.charset_count] = dicsetinfo->charset.from[(WFC_UINT16)first_pos];
                    dicsetinfo->search_charset.to[dicsetinfo->search_charset.charset_count]   = dicsetinfo->initials_fuzzyset.second[i];
                    dicsetinfo->search_charset.charset_count++;
                    dicsetinfo->search_charset.from[dicsetinfo->search_charset.charset_count] = dicsetinfo->charset.from[(WFC_UINT16)second_pos];
                    dicsetinfo->search_charset.to[dicsetinfo->search_charset.charset_count]   = dicsetinfo->initials_fuzzyset.first[i];
                    dicsetinfo->search_charset.charset_count++;
                }
            }

            pinitials_set++;
        }
        dicsetinfo->initials_fuzzyset.fuzzyset_count = initials_set_count;

        /* 分割時検索用あいまい文字セットに追加した場合、文字コード順にソートする */
        if (dicsetinfo->search_charset.charset_count > charset_count) {
            wfc_i_sort_charset(&(dicsetinfo->search_charset));
        }
    } else {
        wfc_sys_memset(&(dicsetinfo->initials_fuzzyset), 0x00, sizeof(dicsetinfo->initials_fuzzyset));
    }

    /* 韻母ファジーセットを設定する */
    if (pfinals_set != NULL) {
        /* 韻母ファジー文字を設定する */
        for (i = 0; i < finals_set_count; i++) {
            if (wfc_sys_nj_strcmp((WFC_CHAR*)(pfinals_set->first), (WFC_CHAR*)(pfinals_set->second)) > 0) {
                /* first < second でない場合、エラー */
                return WFC_SET_ERR_CODE(WFC_ERR_NOT_ALIGNED_FINALS_SET);
            }

            dicsetinfo->finals_fuzzyset.first[i]      = (WFC_CHAR*)(pfinals_set->first);
            dicsetinfo->finals_fuzzyset.first_len[i]  = (WFC_UINT8)(wfc_sys_nj_strlen(dicsetinfo->finals_fuzzyset.first[i]));
            dicsetinfo->finals_fuzzyset.second[i]     = (WFC_CHAR*)(pfinals_set->second);
            dicsetinfo->finals_fuzzyset.second_len[i] = (WFC_UINT8)(wfc_sys_nj_strlen(dicsetinfo->finals_fuzzyset.second[i]));
            dicsetinfo->finals_fuzzyset.use_flg[i]    = pfinals_set->use_flg;

            pfinals_set++;
        }
        dicsetinfo->finals_fuzzyset.fuzzyset_count = finals_set_count;
    } else {
        wfc_sys_memset(&(dicsetinfo->finals_fuzzyset), 0x00, sizeof(dicsetinfo->finals_fuzzyset));
    }

    return 0;
}


/**
 * @brief 入力補正オプション設定関数
 *
 * <b>処理内容</b>
 *  - 入力補正オプションを設定する。
 *
 * @param[in,out]    *wfc_class         WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num        辞書セット番号
 * @param[in]        strength           入力補正：補正強度
 * @param[in]        diff_limit         入力補正：補正差分制限
 * @param[in]        insert_cost        入力補正：挿入コスト
 * @param[in]        delete_cost        入力補正：削除コスト
 * @param[in]        transpose_cost     入力補正：転置コスト
 * @param[in]        *replace_costset   入力補正：置換コスト
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_correct_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, WFC_UINT8 strength, WFC_UINT8 diff_limit,
                                            WFC_UINT8 insert_cost, WFC_UINT8 delete_cost, WFC_UINT8 transpose_cost, NJ_CORRECT_REPLACE_COSTSET *replace_costset) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 入力補正オプションを設定する */
    dicsetinfo->correct_option.strength        = strength;
    dicsetinfo->correct_option.diff_limit      = diff_limit;
    dicsetinfo->correct_option.insert_cost     = insert_cost;
    dicsetinfo->correct_option.delete_cost     = delete_cost;
    dicsetinfo->correct_option.transpose_cost  = transpose_cost;

    /* 置換コストセットを設定する */
    dicsetinfo->correct_option.replace_costset = replace_costset;

    return 0;
}


/**
 * @brief 擬似候補セット設定関数
 *
 * <b>処理内容</b>
 *  - 擬似候補セットを設定する。
 *
 * @param[in,out]    *wfc                 WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num          辞書セット番号
 * @param[in]        *gijiset_predict     予測擬似候補設定テーブルのポインタ
 * @param[in]        *gijiset_convert     変換擬似候補設定テーブルのポインタ
 * @param[in]        *gijiset_eisukana    英数カナ擬似候補設定テーブルのポインタ
 *
 * @retval    戻り値無し
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_giji_table(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num, NJ_GIJISET *gijiset_predict, NJ_GIJISET *gijiset_convert, NJ_GIJISET *gijiset_eisukana) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 予測用擬似候補設定 */
    if (gijiset_predict != NULL) {
        wfc_sys_memcpy(&(dicsetinfo->gijiset[WFC_GIJISET_PREDICT]), (WFC_VOID*)gijiset_predict, sizeof(NJ_GIJISET));
    } else {
        wfc_sys_memset(&(dicsetinfo->gijiset[WFC_GIJISET_PREDICT]), 0x00, sizeof(NJ_GIJISET));
    }

    /* 変換用擬似候補設定 */
    if (gijiset_convert != NULL) {
        wfc_sys_memcpy(&(dicsetinfo->gijiset[WFC_GIJISET_CONVERT]), (WFC_VOID*)gijiset_convert, sizeof(NJ_GIJISET));
    } else {
        wfc_sys_memset(&(dicsetinfo->gijiset[WFC_GIJISET_CONVERT]), 0x00, sizeof(NJ_GIJISET));
    }

    /* 英数カナ用擬似候補設定 */
    if (gijiset_eisukana != NULL) {
        wfc_sys_memcpy(&(dicsetinfo->gijiset[WFC_GIJISET_EISUKANA]), (WFC_VOID*)gijiset_eisukana, sizeof(NJ_GIJISET));
    } else {
        wfc_sys_memset(&(dicsetinfo->gijiset[WFC_GIJISET_EISUKANA]), 0x00, sizeof(NJ_GIJISET));
    }

    return 0;
}


/**
 * @brief 大文字小文字セット設定関数
 *
 * <b>処理内容</b>
 *  - 大文字小文字セットを設定する。
 *
 * @param[in,out]    *wfc_class       WFC_CLASS領域のポインタ
 * @param[in]        dic_set_num      辞書セット番号
 * @param[in]        *pletterset      大文字小文字セットのポインタ
 * @param[in]        letterset_count  大文字小文字セット数
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_capitalize_option(WFC_UINT8 *wfc_class, WFC_UINT8 dic_set_num,
                                               WFC_LETTERSET *pletterset, WFC_UINT16 letterset_count) {
    WFC_CLASS        *wfc;           /* WFC_CLASS領域       */
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報 領域 */
    WFC_UINT16       i;              /* ループカウンタ      */

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (letterset_count > WFC_MAX_LETTERSET) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_LETTERSET_CNT);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = wfc_dic_find_dicsetinfo(wfc, dic_set_num);
    if (dicsetinfo == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_DICSET);
    }

    /* 大文字小文字セットを設定する */
    if (pletterset != NULL) {
        /* 大文字小文字を設定する */
        for (i = 0; i < letterset_count; i++) {
            dicsetinfo->letterset.lower[i] = (NJ_CHAR*)(pletterset->lower);
            dicsetinfo->letterset.upper[i] = (NJ_CHAR*)(pletterset->upper);
            pletterset++;
        }
        dicsetinfo->letterset.letterset_count = letterset_count;
    } else {
        wfc_sys_memset(&(dicsetinfo->letterset), 0x00, sizeof(dicsetinfo->letterset));
    }

    return 0;
}


/**
 * @brief 辞書ルートパス設定関数
 *
 * <b>処理内容</b>
 *  - 辞書のルートパスを設定する
 *
 * @param[in,out]    *wfc_class            WFC_CLASS領域のポインタ
 * @param[in]        *read_only_root_path  読み込み辞書のルートパス
 * @param[in]        *writable_root_path   書き込み可能辞書のルートパス
 *
 * @retval    =0    正常動作
 * @retval    <0     異常
 *
 */
WFC_EXTERN WFC_INT16 wfc_set_dic_root_path(WFC_UINT8 *wfc_class, const WFC_UINT8 *read_only_root_path, const WFC_UINT8 *writable_root_path) {
    WFC_CLASS *wfc;           /* WFC_CLASS領域       */
    WFC_INT32 length[WFC_ROOT_PATH_COUNT];
    WFC_UINT8 root_path_type;

    /* 引数チェック */
    if (wfc_class == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if ((read_only_root_path == NULL) || (writable_root_path == NULL)) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_FILE_PATH);
    }

    /* ルートパス長取得 */
    length[WFC_ROOT_PATH_TYPE_READ_ONLY] = wfc_sys_strlen(read_only_root_path);
    length[WFC_ROOT_PATH_TYPE_WRITABLE] = wfc_sys_strlen(writable_root_path);

    /* ルートパス長チェック */
    if ((length[WFC_ROOT_PATH_TYPE_READ_ONLY] > WFC_FILE_PATH_LEN) ||
        (length[WFC_ROOT_PATH_TYPE_WRITABLE] > WFC_FILE_PATH_LEN)) {
        return WFC_SET_ERR_CODE(WFC_ERR_TOO_LONG_PATH);
    }

    wfc = (WFC_CLASS*)wfc_class;

    /* 読み込み専用ルートパス設定 */
    root_path_type = WFC_ROOT_PATH_TYPE_READ_ONLY;
    if (length[root_path_type] == 0) {
        /* 空文字列のため、初期化を行う ： 読み込み専用ルートパス */
        memset(wfc->load_info.root_path[root_path_type], 0x00, sizeof(wfc->load_info.root_path[root_path_type]));
    } else {
        wfc_sys_strcpy(wfc->load_info.root_path[root_path_type], read_only_root_path);
    }

    /* 書き込み可能ルートパス設定 */
    root_path_type = WFC_ROOT_PATH_TYPE_WRITABLE;
    if (length[root_path_type] == 0) {
        /* 空文字列のため、初期化を行う ： 書き込み可能ルートパス */
        memset(wfc->load_info.root_path[root_path_type], 0x00, sizeof(wfc->load_info.root_path[root_path_type]));
    } else {
        wfc_sys_strcpy(wfc->load_info.root_path[root_path_type], writable_root_path);
    }

    return 0;
}


/****************************************************************************/
/*                          内部公開関数                                    */
/****************************************************************************/
/**
 * @brief DicsetInfo取得関数
 *
 * @param[in]    *wfc           WFC_CLASS領域のポインタ
 * @param[in]    dic_set_num    辞書セット番号
 *
 * @retval    !=NULL    取得したDicsetInfo
 * @retval    NULL      該当するDicsetInfoなし
 *
 * @note 
 *  - 
 *
 */
extern WFC_DIC_SET_INFO* wfc_dic_find_dicsetinfo(WFC_CLASS *wfc, WFC_UINT8 dic_set_num) {
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報領域 */
    WFC_UINT8        dicset_cnt;     /* ループ処理用       */

    /* 引数チェック */
    if ((wfc == NULL) || (dic_set_num == WFC_DIC_SET_TYPE_NONE)) {
        return NULL;
    }

    /* 指定辞書セットの辞書セット情報取得 */
    dicsetinfo = NULL;
    for (dicset_cnt = 0; dicset_cnt < WFC_DIC_SET_USE_MAX; dicset_cnt++) {
        if (wfc->dic_set_info[dicset_cnt].dic_set_num == dic_set_num) {
            dicsetinfo = &(wfc->dic_set_info[dicset_cnt]);
            break;
        }
    }

    return dicsetinfo;
}


/**
 * @brief 辞書情報初期化関数
 *
 * <b>処理内容</b>
 *  - ユーザ辞書、学習辞書、形態素解析学習辞書の初期化を行う。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 * @param[in]        type    辞書タイプ
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 */
extern WFC_INT16 wfc_dic_create_dic(WFC_CLASS *wfc, WFC_UINT16 type) {
    NJ_DIC_HANDLE    dic_handle;     /* 辞書ハンドル＆擬似辞書関数ポインタ */
    WFC_UINT32       dic_size;       /* 辞書サイズ                         */
    WFC_INT16        ret;            /* 関数戻り値                         */
    WFC_INT8         dic_type;       /* 辞書タイプ                         */

    /* 引数チェック */
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (type > WFC_DIC_TYPE_LEARN_UNIQ_ADD) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TYPE);
    }

    /* 辞書初期化パラメータを設定 */
    dic_handle = NULL;
    dic_size   = 0;
    dic_type   = -1;

    switch (type) {
    case WFC_DIC_TYPE_USER:    /* ユーザ辞書 */
        if (wfc->active_dic_set_info->user_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->user_dic_idx].handle;
        dic_size   = wfc->active_dic_set_info->user_dic_size;
        dic_type   = WFC_CREATE_DIC_USER;
        break;

    case WFC_DIC_TYPE_LEARN:    /* 学習辞書 */
        if (wfc->active_dic_set_info->learn_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_idx].handle;
        dic_size   = wfc->active_dic_set_info->learn_dic_size;
        dic_type   = WFC_CREATE_DIC_LEARN;
        break;

    case WFC_DIC_TYPE_USER_ADD:    /* ユーザ辞書:付加情報 */
        if (wfc->active_dic_set_info->user_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->user_dic_idx].handle;
        dic_size   = wfc->active_dic_set_info->user_dic_size;
        dic_type   = WFC_CREATE_DIC_USER_ADD;
        break;

    case WFC_DIC_TYPE_LEARN_ADD:    /* 学習辞書:付加情報 */
        if (wfc->active_dic_set_info->learn_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_idx].handle;
        dic_size   = wfc->active_dic_set_info->learn_dic_size;
        dic_type   = WFC_CREATE_DIC_LEARN_ADD;
        break;

    case WFC_DIC_TYPE_LEARN_UNIQ:    /* 学習辞書(uniq) */
        if (wfc->active_dic_set_info->learn_dic_uniq_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_uniq_idx].handle;
        dic_size   = wfc->active_dic_set_info->learn_dic_uniq_size;
        dic_type   = WFC_CREATE_DIC_LEARN_UNIQ;
        break;

    case WFC_DIC_TYPE_LEARN_UNIQ_ADD:    /* 学習辞書(uniq):付加情報 */
        if (wfc->active_dic_set_info->learn_dic_uniq_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_uniq_idx].handle;
        dic_size   = wfc->active_dic_set_info->learn_dic_uniq_size;
        dic_type   = WFC_CREATE_DIC_LEARN_UNIQ_ADD;
        break;

    default:
        break;
    }

    /* 辞書を初期化 */
    ret = 0;
    if (dic_handle != NULL) {
        ret = njx_create_dic(&(wfc->iwnn), dic_handle, dic_type, dic_size);
    }

    if (ret < 0) {
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_CREATE_DIC);
    }

    return ret;
}


/**
 * @brief 辞書チェック関数
 *
 * <b>処理内容</b>
 *  - ユーザ辞書、学習辞書、形態素解析学習辞書のチェック処理を行う。
 *
 * @param[in,out]    *wfc    WFC_CLASS領域のポインタ
 * @param[in]        type    辞書タイプ
 *
 * @retval    >=0    正常
 * @retval    <0     異常
 */
extern WFC_INT16 wfc_dic_check_dic(WFC_CLASS *wfc, WFC_UINT16 type) {
    NJ_DIC_HANDLE    dic_handle;     /* 辞書ハンドル＆擬似辞書関数ポインタ */
    WFC_UINT32       dic_size;       /* 辞書サイズ                         */
    WFC_INT16        ret;            /* 関数戻り値                         */
    WFC_UINT8        dic_restore;    /* 辞書自動復旧フラグ                 */

    /* 引数チェック */
    if (wfc == NULL) {
        return WFC_SET_ERR_CODE(WFC_ERR_PARAM_NULL_WFC);
    }
    if (type > WFC_DIC_TYPE_LEARN_UNIQ_ADD) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_TYPE);
    }

    /* 辞書チェックパラメータを設定 */
    dic_handle  = NULL;
    dic_size    = 0;
    dic_restore = WFC_DIC_RESTORE_OFF;

    switch (type) {
    case WFC_DIC_TYPE_USER:        /* ユーザ辞書 */
    case WFC_DIC_TYPE_USER_ADD:    /* ユーザ辞書:付加情報 */
        if (wfc->active_dic_set_info->user_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle  = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->user_dic_idx].handle;
        dic_size    = wfc->active_dic_set_info->user_dic_size;
        dic_restore = WFC_DIC_RESTORE_OFF;
        break;

    case WFC_DIC_TYPE_LEARN:        /* 学習辞書 */
    case WFC_DIC_TYPE_LEARN_ADD:    /* 学習辞書:付加情報 */
        if (wfc->active_dic_set_info->learn_dic_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle  = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_idx].handle;
        dic_size    = wfc->active_dic_set_info->learn_dic_size;
        dic_restore = WFC_DIC_RESTORE_OFF;
        break;

    case WFC_DIC_TYPE_LEARN_UNIQ:        /* 学習辞書(uniq) */
    case WFC_DIC_TYPE_LEARN_UNIQ_ADD:    /* 学習辞書(uniq):付加情報 */
        if (wfc->active_dic_set_info->learn_dic_uniq_idx < 0) {
            return WFC_SET_ERR_CODE(WFC_ERR_INTERNAL); /*NCH*/
        }
        dic_handle  = wfc->active_dic_set_info->dicset.dic[(WFC_UINT16)wfc->active_dic_set_info->learn_dic_uniq_idx].handle;
        dic_size    = wfc->active_dic_set_info->learn_dic_uniq_size;
        dic_restore = WFC_DIC_RESTORE_OFF;
        break;

    default:
        break;
    }

    /* 辞書チェック */
    ret = 0;
    if (dic_handle != NULL) {
        ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, dic_handle, dic_restore, dic_size);
    }

    if (ret < 0) {
        ret = WFC_SET_ERR_CODE(WFC_ERR_IWNN_NJX_CHECK_DIC); /*NCH*/
    }

    return ret;
}


/****************************************************************************/
/*                            内部関数                                      */
/****************************************************************************/
/**
 * @brief 空き辞書セット情報領域取得関数
 *
 * @param[in]    *wfc    WFC_CLASS領域のポインタ
 *
 * @retval    !=NULL    空きDicsetInfo
 * @retval    NULL      空きDicsetInfoなし
 *
 * @note 
 *  - 
 *
 */
static WFC_DIC_SET_INFO* wfc_i_find_free_dicsetinfo(WFC_CLASS *wfc) {
    WFC_DIC_SET_INFO *dicsetinfo;    /* 辞書セット情報領域 */
    WFC_UINT8        dicset_cnt;     /* ループ処理用       */


    /* 空き辞書セット情報領域取得 */
    dicsetinfo = NULL;
    for (dicset_cnt = 0; dicset_cnt < WFC_DIC_SET_USE_MAX; dicset_cnt++) {
        if (wfc->dic_set_info[dicset_cnt].dic_set_num == WFC_DIC_SET_TYPE_NONE) {
            dicsetinfo = &(wfc->dic_set_info[dicset_cnt]);
            break;
        }
    }

    return dicsetinfo;
}


/**
 * @brief 辞書設定ファイル内容分割処理関数
 *
 * <b>処理内容</b>
 *  - 辞書設定ファイル情報の内容を分割し、各構造体変数に格納する。
 *
 * @param[in]     *buf        1行読み込みバッファポインタ
 * @param[out]    *dicconf    辞書設定情報バッファポインタ
 * @param[in]     *load_info  辞書セットロード情報ポインタ
 *
 * @retval    >=0    成功
 * @retval    <0     異常
 *
 */
static WFC_INT16 wfc_i_dicconf_read(WFC_UINT8 *buf, WFC_DICCONF_INFO *dicconf, WFC_LOAD_INFO *load_info) {
    WFC_UINT8 *pret;                                          /* 関数戻り値                              */
    WFC_UINT8 *ptmp;                                          /* 内部処理バッファポインタ                */
    WFC_UINT8 *ptmp_save;                                     /* 内部処理バッファポインタ                */
    WFC_INT16 conf_cnt;                                       /* ループ処理用                            */
    WFC_UINT8 tmp[WFC_CONF_BUFFER_SIZE];                      /* 内部処理バッファ                        */
    WFC_UINT8 tmp_dicname[WFC_FILE_PATH_LEN + WFC_TERM_LEN];  /* 一時データ : 辞書ファイル名             */
    WFC_UINT8 root_path_index;                                /* ルートパスインデックス(辞書ファイル名)  */
    WFC_INT32 value;

    /* 初期化 */
    wfc_sys_memset(&tmp, 0x00, sizeof(tmp));
    wfc_sys_memset(&tmp_dicname, 0x00, sizeof(tmp_dicname));
    wfc_sys_memcpy(&tmp, buf, sizeof(tmp));
    ptmp = &tmp[0];

    /* 設定情報内容数分ループする */
    for (conf_cnt = 0; conf_cnt < WFC_MAX_DICCONF_INFO; conf_cnt++) {
        pret = wfc_sys_strtokr(ptmp, (WFC_UINT8*)" ", &ptmp_save);
        if ((pret == NULL) && ((conf_cnt != 1) && (conf_cnt != 2) && (conf_cnt != 3))) {
            return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF);
        }

        if (conf_cnt < 7) {
            /* 格納最大長確認 */
            if ((pret != NULL) && (wfc_sys_strlen(pret) > WFC_FILE_PATH_LEN)) {
                return WFC_SET_ERR_CODE(WFC_ERR_TOO_LONG_PATH);
            }
        }
        switch(conf_cnt) {
        case 0:     /* 辞書ファイル名 */
            if (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0) {
                /* 対象の辞書は辞書によって異なるため、一時データに保存 */
                wfc_sys_strcpy(tmp_dicname, pret);
            }
            break;
        case 1:     /* 拡張情報ファイル名（頻度学習領域） */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->exareaname1, pret);
            }
            break;
        case 2:     /* 拡張情報ファイル名（文字入力用拡張インデックス） */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->exareaname2, pret);
            }
            break;
        case 3:     /* 拡張情報ファイル名（形態素解析用拡張インデックス） */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->exareaname3, pret);
            }
            break;
        case 4:     /* 拡張情報ファイル名（入力補正データ） */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->exareaname4, pret);
            }
            break;
        case 5:     /* 付加情報ファイル名１ */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->addinfo1, pret);
            }
            break;
        case 6:     /* 付加情報ファイル名２ */
            if ((pret != NULL) && (wfc_sys_strcmp(pret, (WFC_UINT8*)"NULL") != 0)) {
                wfc_sys_strcpy(dicconf->addinfo2, pret);
            }
            break;
        case 7:     /* 辞書頻度[変換・辞書引き]-最高頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->h_freq_high = (WFC_UINT16)value;
            break;
        case 8:     /* 辞書頻度[変換・辞書引き]-底上げ頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->h_freq_base = (WFC_UINT16)value;
            break;
        case 9:     /* 辞書頻度[予測]-最高頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->y_freq_high = (WFC_UINT16)value;
            break;
        case 10:     /* 辞書頻度[予測]-底上げ頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->y_freq_base = (WFC_UINT16)value;
            break;
        case 11:     /* 辞書頻度[形態素]-最高頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->m_freq_high = (WFC_UINT16)value;
            break;
        case 12:     /* 辞書頻度[形態素]-底上げ頻度 */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->m_freq_base = (WFC_UINT16)value;
            break;
        case 13:    /* キャッシュ有無 */
            value = wfc_sys_strtol(pret, NULL, 10);
            if ((value < WFC_UINT8_MIN) || (value > WFC_UINT8_MAX)) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->cache_flg = (WFC_UINT8)value;
            break;
        case 14:    /* 検索開始文字 */
            value = wfc_sys_strtol(pret, NULL, 10);
            if ((value < WFC_UINT8_MIN) || (value > WFC_UINT8_MAX)) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->startlen = (WFC_UINT8)value;
            break;
        case 15:    /* 辞書タイプ */
            if ((value = wfc_sys_strtol(pret, NULL, 10)) < WFC_UINT16_MIN) {
                return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF); /*NCH*/
            }
            dicconf->dictype = value;
            break;
        }
        ptmp = NULL;
    }

    /* ルートパスが辞書によって異なるファイル名の設定 */
    switch(dicconf->dictype) {
    case WFC_DIC_TYPE_USER:                   /* ユーザ辞書                                     */
    case WFC_DIC_TYPE_USER_ADD:               /* ユーザ辞書:付加情報                            */
    case WFC_DIC_TYPE_ADDITIONAL:             /* 追加辞書                                       */
    case WFC_DIC_TYPE_LEARN:                  /* 学習辞書                                       */
    case WFC_DIC_TYPE_LEARN_ADD:              /* 学習辞書:付加情報                              */
    /*case WFC_DIC_TYPE_MORPHO:*/             /* 形態素解析学習辞書                             */
    case WFC_DIC_TYPE_LEARN_UNIQ:             /* 学習辞書(uniq)                                 */
    case WFC_DIC_TYPE_LEARN_UNIQ_ADD:         /* 学習辞書(uniq):付加情報                        */
    case WFC_DIC_TYPE_AUTOLEARN:              /* 自動返信学習辞書                               */
        /* 書き込み可能データを選択 */
        root_path_index = WFC_ROOT_PATH_TYPE_WRITABLE;
        break;
    default:                                  /* その他辞書                                     */
        /* 読み込み専用データを選択 */
        root_path_index = WFC_ROOT_PATH_TYPE_READ_ONLY;
        break;
    }

    /* ルートパス追加：辞書ファイル名 */
    return wfc_i_set_root_path(load_info, root_path_index, tmp_dicname, dicconf->dicname);
}


/**
 * @brief ルートパス追加処理
 *
 * @param[in]    *load_info       辞書セットロード情報ポインタ
 * @param[in]    root_path_index  ルートパスindex
 * @param[in]    *from_path_str   結合元ファイルパス
 * @param[out]   *to_path_str     結合後ファイルパス
 *
 * @retval    =1    パスを更新
 * @retval    =0    パスを未更新
 * @retval    <0    エラー発生
 */
static WFC_INT16 wfc_i_set_root_path(WFC_LOAD_INFO *load_info, WFC_UINT8 root_path_index, WFC_UINT8 *from_path_str, WFC_UINT8 *to_path_str) {
    WFC_INT32 length;
    WFC_UINT8 tmp[WFC_FILE_PATH_LEN + WFC_TERM_LEN];

    length = wfc_sys_strlen(from_path_str);

    if ((length > 0) &&                            /* 条件１：結合元ファイルパスが設定 */
        (root_path_index < WFC_ROOT_PATH_COUNT)) { /* 条件２：ルートパスindexが有効値  */
        /* 結合時のファイル名の最大長チェック */
        if ((wfc_sys_strlen(load_info->root_path[root_path_index]) + length) > WFC_FILE_PATH_LEN) {
            return WFC_SET_ERR_CODE(WFC_ERR_TOO_LONG_PATH);
        }

        /* ファイル名を一時退避(from_path_str = to_path_strの場合に必要) */
        wfc_sys_strcpy(tmp, from_path_str);

        /* ルートパスを追加したファイル名を保存 */
        wfc_sys_sprintf(to_path_str, (WFC_UINT8*)"%s%s", load_info->root_path[root_path_index], tmp);

        return 1;
    }

    return 0;
}


/**
 * @brief 辞書ロード関数
 *
 * <b>処理内容</b>
 *  - 指定辞書のロード処理＆設定を行う。
 *
 * @param[in,out]    *wfc          WFC_CLASS領域のポインタ
 * @param[out]       *dicsetinfo   辞書セット別辞書設定
 * @param[in]        *confinfo     辞書設定情報バッファポインタ
 * @param[in]        diccnt        辞書マウント位置
 *
 * @retval   =1     正常終了(辞書ロードあり)
 * @retval   =0     正常終了(辞書ロードなし)
 * @retval   <0     異常
 *
 */
static WFC_INT16 wfc_i_load_dictionary(WFC_CLASS *wfc, WFC_DIC_SET_INFO *dicsetinfo, WFC_DICCONF_INFO *confinfo, WFC_UINT8 diccnt) {
    WFC_UINT8 *pfilename;                          /* ファイル名格納用バッファポインタ */
    WFC_FILE  *fp;                                 /* ファイルポインタ                 */
    WFC_UINT8 *cache_area;                         /* キャッシュ領域                   */
    NJ_DIC_INFO *nj_dic_info = NULL;               /* 辞書情報                         */
    NJ_DIC_INFO *tmp_dic_info;                     /* 辞書情報                         */
    NJ_STORAGE_DIC_INFO *nj_storage_dic_info = NULL; /* ストレージ辞書情報             */
    WFC_DIC_PROP *dicprop = NULL;                  /* 辞書管理情報                     */
    WFC_UINT8 *p_extarea_type = NULL;              /* 拡張領域タイプ                   */
    WFC_INT32 size;                                /* ファイルサイズ                   */
    WFC_INT32 ext_area_size, ext_area_size_tmp;    /* 拡張領域サイズ                   */
    WFC_INT16 ret;                                 /* 関数戻り値                       */
    WFC_UINT8 filename[256];                       /* ファイル名格納用バッファ         */
    WFC_INT8  create_type;                         /* 作成辞書タイプ                   */

    if (diccnt >= NJ_MAX_DIC) {
        switch (confinfo->dictype) {
        case WFC_DIC_TYPE_RULE_H:
        case WFC_DIC_TYPE_RULE_Y:
        case WFC_DIC_TYPE_RULE_M:
        case WFC_DIC_TYPE_PARSE:
        case WFC_DIC_TYPE_PAIR_LIST:
        case WFC_DIC_TYPE_CONNECTION:
        case WFC_DIC_TYPE_CATEGORY_RULE:
            break;
        default:
            return WFC_SET_ERR_CODE(WFC_ERR_DIC_NO_FREE_AREA);
        }
    } else {
        /* 辞書タイプ保存 */
        dicprop = &(dicsetinfo->dicprops[diccnt]);
        dicprop->dictype = confinfo->dictype;

        nj_dic_info = &(dicsetinfo->dicset.dic[diccnt]);
        nj_storage_dic_info = &(dicsetinfo->storage_dicinfo[diccnt]);
        p_extarea_type = &(dicsetinfo->extarea_type[diccnt]);
    }

    /* ユーザ辞書、学習辞書、擬似辞書はdicnameがNULLが設定されてくるので、擬似辞書以外で確認 */
    if ((wfc_sys_strlen(confinfo->dicname) <= 0) &&
        ((confinfo->dictype < WFC_DIC_TYPE_EXGIJI) &&
        ((confinfo->dictype != WFC_DIC_TYPE_USER) &&
         (confinfo->dictype != WFC_DIC_TYPE_USER_ADD) &&
         (confinfo->dictype != WFC_DIC_TYPE_LEARN) &&
         (confinfo->dictype != WFC_DIC_TYPE_LEARN_ADD) &&
         (confinfo->dictype != WFC_DIC_TYPE_LEARN_UNIQ) &&
         (confinfo->dictype != WFC_DIC_TYPE_LEARN_UNIQ_ADD)))) {
        return WFC_SET_ERR_CODE(WFC_ERR_INVALID_FORMAT_CONF);
    }

    ret = 0;
    switch (confinfo->dictype) {
    case WFC_DIC_TYPE_USER:         /* ユーザ辞書           */
    case WFC_DIC_TYPE_USER_ADD:     /* ユーザ辞書:付加情報  */
    case WFC_DIC_TYPE_ADDITIONAL:   /* 追加辞書             */
        /* ユーザ辞書ファイル名を設定する */
        if (wfc_sys_strlen(confinfo->dicname) > 0) {
            /* ユーザ辞書ファイル名が指定されている場合は、指定ファイル名を設定する */
            pfilename = confinfo->dicname;
        } else {
            /* ユーザ辞書ファイル名が指定されていない場合は、既定のファイル名を設定する */
            wfc_sys_sprintf(filename, (WFC_UINT8*)"%s/%s_%02d_%02d.a", WFC_REWRITE_DIR, (WFC_UINT8*)"userw", diccnt, dicsetinfo->dic_set_num);
            pfilename = filename;
            dicprop->default_name = 1;
        }

        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, pfilename);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, pfilename, &(nj_dic_info->handle));
            if (size > 0) {
                /* ユーザ辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, WFC_DIC_RESTORE_OFF, size);

                if (ret < 0) {
                    wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                }
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は、新規でユーザ辞書領域を作成 */
            if ((size <= 0) || (ret < 0)) {

                /* ユーザ辞書領域の初期化 */
                if (confinfo->dictype == WFC_DIC_TYPE_USER_ADD) {
                    create_type = WFC_CREATE_DIC_USER_ADD;
                    size = NJ_USER2_DIC_SIZE;
                } else {
                    create_type = WFC_CREATE_DIC_USER;
                    size = NJ_USER_DIC_SIZE;
                }
                nj_dic_info->handle = (NJ_DIC_HANDLE)wfc_sys_malloc(size, wfc->func_allocator);
                ret = njx_create_dic(&(wfc->iwnn), nj_dic_info->handle, create_type, size);
                if (ret < 0) {
                    if (nj_dic_info->handle != NULL) {
                        wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                        nj_dic_info->handle = NULL;
                    }
                    break;
                }
            }
            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, nj_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        } else {
            if (confinfo->dictype == WFC_DIC_TYPE_USER_ADD) {
                size = NJ_USER2_DIC_SIZE;
            } else {
                size = NJ_USER_DIC_SIZE;
            }
        }

        wfc_sys_strcpy(dicprop->name, pfilename);
        if ((confinfo->dictype != WFC_DIC_TYPE_ADDITIONAL) &&
            (dicsetinfo->user_dic_idx < 0)) {
            /* 先頭にあるユーザ辞書の情報を保存する */
            dicsetinfo->user_dic_idx  = diccnt;
            dicsetinfo->user_dic_size = size;
            dicsetinfo->user_dic_type = (WFC_UINT8)confinfo->dictype;
        }
        nj_dic_info->type                               = NJ_DIC_H_TYPE_NORMAL;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_LEARN:         /* 学習辞書           */
    case WFC_DIC_TYPE_LEARN_ADD:     /* 学習辞書:付加情報  */
    /*case WFC_DIC_TYPE_MORPHO:*/    /* 形態素解析学習辞書 */
    case WFC_DIC_TYPE_AUTOLEARN:     /* 自動返信学習辞書   */
        /* 学習辞書ファイル名を設定する */
        if (wfc_sys_strlen(confinfo->dicname) > 0) {
            /* 学習辞書ファイル名が指定されている場合は、指定ファイル名を設定する */
            pfilename = confinfo->dicname;
        } else {
            /* 学習辞書ファイル名が指定されていない場合は、既定のファイル名を設定する */
            wfc_sys_sprintf(filename, (WFC_UINT8*)"%s/%s_%02d_%02d.a", WFC_REWRITE_DIR, (WFC_UINT8*)"userl", diccnt, dicsetinfo->dic_set_num);
            pfilename = filename;
            dicprop->default_name = 1;
        }

        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, pfilename);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, pfilename, &(nj_dic_info->handle));
            if (size > 0) {
                /* 学習辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, WFC_DIC_RESTORE_OFF, size);

                if (ret < 0) {
                    wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                }
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は、新規で学習辞書領域を作成 */
            if ((size <= 0) || (ret < 0)) {

                /* 学習辞書領域の初期化 */
                if (confinfo->dictype == WFC_DIC_TYPE_LEARN_ADD) {
                    create_type = WFC_CREATE_DIC_LEARN_ADD;
                    size = WFC_LEARN_DIC_ADD_SIZE;
                } else {
                    create_type = WFC_CREATE_DIC_LEARN;
                    size = WFC_LEARN_DIC_SIZE;
                }
                nj_dic_info->handle = (NJ_DIC_HANDLE)wfc_sys_malloc(size, wfc->func_allocator);
                ret = njx_create_dic(&(wfc->iwnn), nj_dic_info->handle, create_type, size);

                if (ret < 0) {
                    if (nj_dic_info->handle != NULL) {
                        wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                        nj_dic_info->handle = NULL;
                    }
                    break;
                }
            }
            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, nj_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        } else {
            if (confinfo->dictype == WFC_DIC_TYPE_LEARN_ADD) {
                size = WFC_LEARN_DIC_ADD_SIZE;
            } else {
                size = WFC_LEARN_DIC_SIZE;
            }
        }

        wfc_sys_strcpy(dicprop->name, pfilename);
        if ((confinfo->dictype != WFC_DIC_TYPE_AUTOLEARN) &&
            (dicsetinfo->learn_dic_idx < 0)) {
            /* 先頭にある学習辞書の情報を保存する */
            dicsetinfo->learn_dic_idx  = diccnt;
            dicsetinfo->learn_dic_size = size;
            dicsetinfo->learn_dic_type = (WFC_UINT8)confinfo->dictype;
        }
        nj_dic_info->type                               = NJ_DIC_H_TYPE_NORMAL;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;

        /* exareaname2の値がファイルパスでないため、拡張インデックス領域のルートパスは設定しない */

        if ((nj_dic_info->handle != NULL) &&
            (wfc_sys_strcmp(confinfo->exareaname2, (WFC_UINT8*)WFC_CONF_EXT_USED) == 0)) {
            /*
             * 拡張インデックス領域を使用したい場合、
             * wfc_learndic_ext_used(1)へのポインターを設定する
             * (本処理は学習辞書のみの固有処理となる)
             */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = (NJ_INT32 *)WFC_LEARNDIC_EXT_USED;
        } else {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        }
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_LEARN_UNIQ:         /* 学習辞書(uniq)          */
    case WFC_DIC_TYPE_LEARN_UNIQ_ADD:     /* 学習辞書(uniq):付加情報 */
        /* 学習辞書ファイル名を設定する */
        if (wfc_sys_strlen(confinfo->dicname) > 0) {
            /* 学習辞書ファイル名が指定されている場合は、指定ファイル名を設定する */
            pfilename = confinfo->dicname;
        } else {
            /* 学習辞書ファイル名が指定されていない場合は、既定のファイル名を設定する */
            wfc_sys_sprintf(filename, (WFC_UINT8*)"%s/%s_%02d_%02d.a", WFC_REWRITE_DIR, (WFC_UINT8*)"userlu", diccnt, dicsetinfo->dic_set_num);
            pfilename = filename;
            dicprop->default_name = 1;
        }

        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, pfilename);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, pfilename, &(nj_dic_info->handle));
            if (size > 0) {
                /* 学習辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, WFC_DIC_RESTORE_OFF, size);

                if (ret < 0) {
                    wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                }
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は、新規で学習辞書領域を作成 */
            if ((size <= 0) || (ret < 0)) {

                /* 学習辞書領域の初期化 */
                if (confinfo->dictype == WFC_DIC_TYPE_LEARN_UNIQ_ADD) {
                    create_type = WFC_CREATE_DIC_LEARN_UNIQ_ADD;
                    size = WFC_LEARN_DIC_UNIQ_ADD_SIZE;
                } else {
                    create_type = WFC_CREATE_DIC_LEARN_UNIQ;
                    size = WFC_LEARN_DIC_UNIQ_SIZE;
                }
                nj_dic_info->handle = (NJ_DIC_HANDLE)wfc_sys_malloc(size, wfc->func_allocator);
                ret = njx_create_dic(&(wfc->iwnn), nj_dic_info->handle, create_type, size);
                if (ret < 0) {
                    if (nj_dic_info->handle != NULL) {
                        wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                        nj_dic_info->handle = NULL;
                    }
                    break;
                }
            }
            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, nj_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        } else {
            if (confinfo->dictype == WFC_DIC_TYPE_LEARN_UNIQ_ADD) {
                size = WFC_LEARN_DIC_UNIQ_ADD_SIZE;
            } else {
                size = WFC_LEARN_DIC_UNIQ_SIZE;
            }
        }

        wfc_sys_strcpy(dicprop->name, pfilename);
        if (dicsetinfo->learn_dic_uniq_idx < 0) {
            /* 先頭にある学習辞書の情報を保存する */
            dicsetinfo->learn_dic_uniq_idx  = diccnt;
            dicsetinfo->learn_dic_uniq_size = size;
            dicsetinfo->learn_dic_uniq_type = (WFC_UINT8)confinfo->dictype;
        }
        nj_dic_info->type                               = NJ_DIC_H_TYPE_NORMAL;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;

        /* exareaname2の値がファイルパスでないため、拡張インデックス領域のルートパスは設定しない */

        if ((nj_dic_info->handle != NULL) &&
            (wfc_sys_strcmp(confinfo->exareaname2, (WFC_UINT8*)WFC_CONF_EXT_USED) == 0)) {
            /*
             * 拡張インデックス領域を使用したい場合、
             * wfc_learndic_ext_used(1)へのポインターを設定する
             * (本処理は学習辞書のみの固有処理となる)
             */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = (NJ_INT32 *)WFC_LEARNDIC_EXT_USED;
        } else {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        }
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_TANKAN:    /* 単漢字辞書 */
        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(nj_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, WFC_DIC_RESTORE_OFF, size);

                if (ret < 0) {
                    wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                    nj_dic_info->handle = NULL;
                }
            } else {
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, nj_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }

        wfc_sys_strcpy(dicprop->name, confinfo->dicname);
        nj_dic_info->type                               = NJ_DIC_H_TYPE_NORMAL;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;

        /* 付加情報領域のルートパスを設定 */
        if (((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo1, confinfo->addinfo1)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo2, confinfo->addinfo2)) < 0)) {
            /* [ルートパス + ファイルパス]設定でErrorが発生したため、ロードしたファイルを解放して終了 */
            wfc_i_unused_file(wfc, nj_dic_info->handle);
            wfc_i_free_file(wfc);
            break;
        }

        /* 付加情報1 */
        if (wfc_sys_strlen(confinfo->addinfo1) > 0) {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[0] = wfc_i_use_file(wfc, confinfo->addinfo1);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[0] == NULL) {
                if (wfc_com_read_binary(wfc, confinfo->addinfo1, (NJ_UINT8**)&(nj_dic_info->add_info[0])) < 0) {
                    nj_dic_info->add_info[0] = NULL;
                } else {
                    /* ファイルロード情報を追加する */
                    wfc_i_add_file(wfc, confinfo->addinfo1, (WFC_UINT8 *)nj_dic_info->add_info[0], NJ_DIC_H_TYPE_NORMAL);
                }
            }
        } else {
            nj_dic_info->add_info[0] = NULL;
        }

        /* 付加情報2 */
        if (wfc_sys_strlen(confinfo->addinfo2) > 0) {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[1] = wfc_i_use_file(wfc, confinfo->addinfo2);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[1] == NULL) {
                if (wfc_com_read_binary(wfc, confinfo->addinfo2, (NJ_UINT8**)&(nj_dic_info->add_info[1])) < 0) {
                    nj_dic_info->add_info[1] = NULL;
                } else {
                    /* ファイルロード情報を追加する */
                    wfc_i_add_file(wfc, confinfo->addinfo2, (WFC_UINT8 *)nj_dic_info->add_info[1], NJ_DIC_H_TYPE_NORMAL);
                }
            }
        } else {
            nj_dic_info->add_info[1] = NULL;
        }

        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_STORAGE:    /* ストレージ辞書 */
        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            fp = NULL;
            if (wfc_sys_fopen(&fp, (WFC_UINT8 *)confinfo->dicname, (WFC_UINT8 *)"rb") == NULL) {
                /* ファイルオープン失敗 */
                nj_dic_info->handle = NULL;
                ret = -1;
                break;
            }

            wfc_sys_setbuf(fp, NULL);
            size = njx_get_storage_dic_cache_size(&(wfc->iwnn), (NJ_FILE*)fp, NJ_STORAGE_MODE_DEFAULT);
            /* キャッシュサイズ取得に失敗した場合は処理中断 */
            if (size <= 0) {
                ret = -1;
                wfc_sys_fclose(fp);
                break;
            }

            cache_area = (NJ_UINT8 *)wfc_sys_malloc(size, wfc->func_allocator);
            /* キャッシュサイズ分の領域確保に失敗した場合は処理中断 */
            if (cache_area == NULL) {
                ret = WFC_SET_ERR_CODE(WFC_ERR_FAILED_SYS_MALLOC);
                wfc_sys_fclose(fp);
                break;
            }

            if (njx_set_storage_dic_info(&(wfc->iwnn), nj_storage_dic_info, (NJ_FILE*)fp, cache_area, size, NJ_STORAGE_MODE_DEFAULT) < 0) {
                nj_dic_info->handle = NULL;
                wfc_sys_free(cache_area, wfc->func_allocator);
                ret = -1;
                wfc_sys_fclose(fp);
                break;
            }

            /* 辞書領域をチェックする */
            ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, (NJ_DIC_HANDLE)nj_storage_dic_info, WFC_DIC_RESTORE_OFF, size);
            if (ret < 0) {
                nj_dic_info->handle = NULL;
                wfc_sys_free(cache_area, wfc->func_allocator);
                wfc_sys_fclose(fp);
                break;
            }
            nj_dic_info->handle = (NJ_DIC_HANDLE)nj_storage_dic_info;

            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, (NJ_DIC_HANDLE)nj_storage_dic_info, NJ_DIC_H_TYPE_ON_STORAGE);
        }

        nj_dic_info->type   = NJ_DIC_H_TYPE_ON_STORAGE;
        nj_dic_info->limit = confinfo->startlen;

        /* 拡張インデックス領域、付加情報領域のルートパスを設定 */
        if (((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_WRITABLE, confinfo->exareaname1, confinfo->exareaname1)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname2, confinfo->exareaname2)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname3, confinfo->exareaname3)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname4, confinfo->exareaname4)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo1, confinfo->addinfo1)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo2, confinfo->addinfo2)) < 0)) {
            /* [ルートパス + ファイルパス]設定でErrorが発生したため、ロードしたファイルを解放して終了 */
            wfc_i_unused_file(wfc, nj_dic_info->handle);
            wfc_i_free_file(wfc);
            break;
        }

        /* 頻度学習領域 */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname1) <=0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        } else {
            ret = njx_get_ext_area_size(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle, (WFC_UINT32*)&ext_area_size);
            if (ret <= 0) {
                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
            } else {
                wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT], confinfo->exareaname1);

                /* 同一ファイルがロード済みか検索する */
                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, confinfo->exareaname1);

                /* 同一ファイルをロードしていなかった場合 */
                if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
                    /* 頻度学習領域ファイルをロードする */
                    ext_area_size_tmp = wfc_com_read_binary(wfc, confinfo->exareaname1, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]));

                    /* ファイルのロードが失敗した場合、ファイルサイズが異なる場合、新規で頻度学習領域を作成する */
                    if ((ext_area_size_tmp < 0) || (ext_area_size_tmp != ext_area_size)) {
                        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                            wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                        }

                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID *)wfc_sys_malloc(ext_area_size, wfc->func_allocator);
                        ret = njx_init_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle,
                                                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], ext_area_size);
                        if (ret > 0){
                            /* 正常に初期化成功 */
                        } else {
                            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                                wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                            }
                        }
                    }
                    ret = njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle,
                                             nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], ext_area_size, NJ_TYPE_EXT_AREA_DEFAULT);
                    if (ret <= 0) {
                        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                            wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                        }
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname1, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 文字入力用拡張インデックス */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname2) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_INPUT], confinfo->exareaname2);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = wfc_i_use_file(wfc, confinfo->exareaname2);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname2, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle,
                                           nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], ext_area_size, NJ_TYPE_EXT_AREA_INPUT) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname2, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 形態素解析用拡張インデックス */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname3) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_MORPHO], confinfo->exareaname3);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = wfc_i_use_file(wfc, confinfo->exareaname3);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname3, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle,
                                           nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], ext_area_size, NJ_TYPE_EXT_AREA_MORPHO) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname3, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 入力補正データ */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname4) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_CORRECT], confinfo->exareaname4);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = wfc_i_use_file(wfc, confinfo->exareaname4);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname4, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle,
                                          nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], ext_area_size, NJ_TYPE_EXT_AREA_CORRECT) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname4, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 付加情報1 */
        if (wfc_sys_strlen(confinfo->addinfo1) <= 0) {
            nj_dic_info->add_info[0] = NULL;
        } else {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[0] = wfc_i_use_file(wfc, confinfo->addinfo1);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[0] == NULL) {
                size = wfc_com_read_binary(wfc, confinfo->addinfo1, (NJ_UINT8**)&(nj_dic_info->add_info[0]));
                if (size <= 0) {
                    nj_dic_info->add_info[0] = NULL;
                } else {
                    if (njx_check_additional_info(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle, nj_dic_info->add_info[0], size) < 0) {
                        wfc_sys_free(nj_dic_info->add_info[0], wfc->func_allocator);
                        nj_dic_info->add_info[0] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->addinfo1, (WFC_UINT8 *)nj_dic_info->add_info[0], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 付加情報2 */
        if (wfc_sys_strlen(confinfo->addinfo2) <= 0) {
            nj_dic_info->add_info[1] = NULL;
        } else {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[1] = wfc_i_use_file(wfc, confinfo->addinfo2);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[1] == NULL) {
                size = wfc_com_read_binary(wfc, confinfo->addinfo2, (NJ_UINT8**)&(nj_dic_info->add_info[1]));
                if (size <= 0) {
                    nj_dic_info->add_info[1] = NULL;
                } else {
                    if (njx_check_additional_info(&(wfc->iwnn), NJ_DIC_H_TYPE_ON_STORAGE, nj_dic_info->handle, nj_dic_info->add_info[1], size) < 0) {
                        wfc_sys_free(nj_dic_info->add_info[1], wfc->func_allocator);
                        nj_dic_info->add_info[1] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->addinfo2, (WFC_UINT8 *)nj_dic_info->add_info[1], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
            *p_extarea_type = WFC_EXT_TYPE_FREQ_LEARN;
        }
        ret = 1;
        break;

    case WFC_DIC_TYPE_RULE_H:    /* ルール辞書(変換用):21 */
        /* 同一ファイルがロード済みか検索する */
        dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN] = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN] == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN]));
            if (size <= 0) {
                ret = (-1);
                break;
            } else {
                /* ファイルロード情報を追加する */
                wfc_i_add_file(wfc, confinfo->dicname, dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN], NJ_DIC_H_TYPE_NORMAL);
            }
        }

        /* 分割辞書セットにも設定する */
        dicsetinfo->parse_dicset.rHandle[NJ_MODE_TYPE_HENKAN] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
        /* 文字繋がり頻度辞書セットにも設定する */
        dicsetinfo->connection_dicset.rHandle[NJ_MODE_TYPE_HENKAN] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
        /* 英字辞書セットにも設定する */
        dicsetinfo->alphabet_dicset.rHandle[NJ_MODE_TYPE_HENKAN] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN];
        ret = 1;
        break;

    case WFC_DIC_TYPE_RULE_Y:    /* ルール辞書(予測用):22 */
        /* 同一ファイルがロード済みか検索する */
        dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU] == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU]));
            if (size <= 0) {
                ret = (-1);
                break;
            } else {
                /* ファイルロード情報を追加する */
                wfc_i_add_file(wfc, confinfo->dicname, dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU], NJ_DIC_H_TYPE_NORMAL);
            }
        }

        /* 分割辞書セットにも設定する */
        dicsetinfo->parse_dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU];
        /* 英字辞書セットにも設定する */
        dicsetinfo->alphabet_dicset.rHandle[NJ_MODE_TYPE_YOSOKU] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_YOSOKU];
        ret = 1;
        break;

    case WFC_DIC_TYPE_RULE_M:    /* ルール辞書(形態素用):23 */
        /* 同一ファイルがロード済みか検索する */
        dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO] = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO] == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO]));
            if (size <= 0) {
                ret = (-1);
                break;
            } else {
                /* ファイルロード情報を追加する */
                wfc_i_add_file(wfc, confinfo->dicname, dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO], NJ_DIC_H_TYPE_NORMAL);
            }
        }

        /* 分割辞書セットにも設定する */
        dicsetinfo->parse_dicset.rHandle[NJ_MODE_TYPE_MORPHO] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO];
        /* 英字辞書セットにも設定する */
        dicsetinfo->alphabet_dicset.rHandle[NJ_MODE_TYPE_MORPHO] = dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_MORPHO];
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXGIJI:    /* 標準擬似候補辞書:31 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        if (dicsetinfo->gijidic_idx < 0) {
            /* 先頭にある標準擬似候補辞書の情報を保存する */
            dicsetinfo->gijidic_idx = diccnt;
        }
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXPREDG:    /* 絞込予測擬似辞書:32 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_pred_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMC:    /* 数字交じり変換擬似辞書:33 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmcgiji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMF:    /* 数字繋がり予測擬似辞書:34 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmfgiji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;

        wfc_sys_sprintf(filename, (WFC_UINT8*)"%s_%02d_%02d", (WFC_UINT8*)"nmfgiji_extarea_default", diccnt, dicsetinfo->dic_set_num);
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, filename);
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)wfc_sys_malloc(sizeof(NJG_NMF_DIVINF), wfc->func_allocator);
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                wfc_i_add_file(wfc, filename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
            }
        }

        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMSC:    /* 数詞付き数字変換擬似辞書:35 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmscgiji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXHRL:    /* 品詞繋がり学習擬似辞書:36 */
        if (njex_hrl_get_ext_area_size(&(wfc->iwnn), dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN], (WFC_UINT32*)&ext_area_size) != 0) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
            ret = (-1);
            break;
        } else {
            wfc_sys_memset(filename, 0x00, sizeof(filename));
            ext_area_size_tmp = 0;

            /* 頻度学習領域に書き込み可能データルートパスを設定 */
            if ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_WRITABLE, confinfo->exareaname1, confinfo->exareaname1)) < 0) {
                /* [ルートパス + ファイルパス]設定でErrorが発生したが、ロードしたファイルがないため、そのまま終了 */
                break;
            }

            /* 拡張情報ファイル名を設定する */
            if (wfc_sys_strlen(confinfo->exareaname1) > 0) {
                /* 拡張情報ファイル名が指定されている場合は、指定ファイル名を設定する */
                pfilename = confinfo->exareaname1;
            } else {
                /* 拡張情報ファイル名が指定されていない場合は、既定のファイル名を設定する */
                wfc_sys_sprintf(filename, (WFC_UINT8*)"%s/%s_%02d_%02d.a", WFC_REWRITE_DIR, (WFC_UINT8*)"extarea", diccnt, dicsetinfo->dic_set_num);
                pfilename = filename;
                dicprop->default_name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = 1;
            }

            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT], pfilename);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, pfilename);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
                /* 拡張情報ファイルをロードする */
                ext_area_size_tmp = wfc_com_read_binary(wfc, pfilename, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]));

                /* 拡張情報ファイルのロードが失敗した場合、ファイルサイズが異なる場合、新規で頻度学習領域を作成 */
                if ((ext_area_size_tmp < 0) || (ext_area_size_tmp != ext_area_size)) {
                    if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                    }

                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID *)wfc_sys_malloc(ext_area_size, wfc->func_allocator);
                    ret = njex_hrl_init_ext_area(&(wfc->iwnn), dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN],
                                                 nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], ext_area_size);
                    if (ret == 0) {
                        /* 正常に初期化成功 */
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, pfilename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
                    } else {
                        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                            wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                        }
                        break;
                    }
                } else {
                    /* ファイルロード情報を追加する */
                    wfc_i_add_file(wfc, pfilename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
                }
            }
        }

        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_hrl_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        /* NJ_TYPE_EXT_AREA_DEFAULTは上記処理で設定済み */
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
            *p_extarea_type = WFC_EXT_TYPE_FREQ_LEARN;
        }
        ret = 1;
        break;

    case WFC_DIC_TYPE_AI_GIJI:    /* AI予測用擬似辞書:38 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_aip_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_CMPDG_GIJI:    /* 複合語予測用擬似辞書:39 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_cmpdg_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_RMN_GIJI:    /* 残文字予測用擬似辞書:44 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_rmn_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;

        wfc_sys_sprintf(filename, (WFC_UINT8*)"%s_%02d_%02d", (WFC_UINT8*)"rmngiji_extarea_default", diccnt, dicsetinfo->dic_set_num);
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, filename);
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)wfc_sys_malloc(sizeof(NJEX_RMN_WORK), wfc->func_allocator);
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                wfc_i_add_file(wfc, filename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
            }
        }

        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMSC_ZH_CN_PINYIN:    /* 数詞付き数字変換擬似辞書(簡体字-PinYin用):45 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmscgiji_dic_zh;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;

        wfc_sys_sprintf(filename, (WFC_UINT8*)"%s_%02d_%02d", (WFC_UINT8*)"nmscgiji_zh_cn_pinyin_extarea_default", diccnt, dicsetinfo->dic_set_num);
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, filename);
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)wfc_sys_malloc(sizeof(NJEX_NMSCZH_WORK), wfc->func_allocator);
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                wfc_i_add_file(wfc, filename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->font_type = NJEX_NMSCZH_FONT_TYPE_SIMPLIFIED;
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->input_type = NJEX_NMSCZH_INPUT_TYPE_PINYIN;
            }
        }

        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMSC_ZH_TW_PINYIN:    /* 数詞付き数字変換擬似辞書(繁体字-PinYin用):46 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmscgiji_dic_zh;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;

        wfc_sys_sprintf(filename, (WFC_UINT8*)"%s_%02d_%02d", (WFC_UINT8*)"nmscgiji_zh_tw_pinyin_extarea_default", diccnt, dicsetinfo->dic_set_num);
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, filename);
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)wfc_sys_malloc(sizeof(NJEX_NMSCZH_WORK), wfc->func_allocator);
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                wfc_i_add_file(wfc, filename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->font_type = NJEX_NMSCZH_FONT_TYPE_TRADITIONAL;
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->input_type = NJEX_NMSCZH_INPUT_TYPE_PINYIN;
            }
        }

        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXNMSC_ZH_TW_BOPOMOFO:    /* 数詞付き数字変換擬似辞書(繁体字-Bopomofo用):47 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_nmscgiji_dic_zh;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;

        wfc_sys_sprintf(filename, (WFC_UINT8*)"%s_%02d_%02d", (WFC_UINT8*)"nmscgiji_zh_tw_bopomofo_extarea_default", diccnt, dicsetinfo->dic_set_num);
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, filename);
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID*)wfc_sys_malloc(sizeof(NJEX_NMSCZH_WORK), wfc->func_allocator);
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                wfc_i_add_file(wfc, filename, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_PROGRAM);
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->font_type = NJEX_NMSCZH_FONT_TYPE_TRADITIONAL;
                ((NJEX_NMSCZH_WORK *)(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]))->input_type = NJEX_NMSCZH_INPUT_TYPE_BOPOMOFO;
            }
        }

        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXFZK:    /* 助詞始まり用付属語擬似辞書:48 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_fzk_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXPCP:    /* 助詞補完予測擬似辞書:49 */
        if (wfc_sys_strlen(confinfo->exareaname1) <= 0) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
            ret = (-1);
            break;
        } else {
            /* 頻度学習領域に読み込み専用データルートパスを設定 */
            if ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname1, confinfo->exareaname1)) < 0) {
                /* [ルートパス + ファイルパス]設定でErrorが発生したが、ロードしたファイルがないため、そのまま終了 */
                break;
            }

            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT], confinfo->exareaname1);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, confinfo->exareaname1);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname1, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]));
                if (ext_area_size <= 0) {
                    if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                    }
                    ret = (-1);
                    break;
                } else {
                    /* ファイルロード情報を追加する */
                    wfc_i_add_file(wfc, confinfo->exareaname1, (NJ_UINT8*)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_NORMAL);
                }
            }
        }

        nj_dic_info->handle = (NJ_DIC_HANDLE)njex_pcp_giji_dic;
        nj_dic_info->type = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit = confinfo->startlen;
        /* NJ_TYPE_EXT_AREA_DEFAULTは上記処理で設定済み */
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0] = NULL;
        nj_dic_info->add_info[1] = NULL;
        nj_dic_info->srhCache = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_EXSMP:    /* 記号交じり予測擬似辞書:50 */
        nj_dic_info->handle = (NJ_DIC_HANDLE)njex_smp_giji_dic;
        nj_dic_info->type = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0] = NULL;
        nj_dic_info->add_info[1] = NULL;
        nj_dic_info->srhCache = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

    case WFC_DIC_TYPE_CTRLCONV:    /* 不自然な変換抑制擬似辞書:51 */
        nj_dic_info->handle = (NJ_DIC_HANDLE)njex_ctrlconv_giji_dic;
        nj_dic_info->type = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0] = NULL;
        nj_dic_info->add_info[1] = NULL;
        nj_dic_info->srhCache = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;

case WFC_DIC_TYPE_EXFEP:    /* 定型表現予測擬似辞書:52 */
        nj_dic_info->handle                             = (NJ_DIC_HANDLE)njex_fep_giji_dic;
        nj_dic_info->type                               = NJ_DIC_H_TYPE_PROGRAM;
        nj_dic_info->limit                              = confinfo->startlen;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        nj_dic_info->add_info[0]                        = NULL;
        nj_dic_info->add_info[1]                        = NULL;
        nj_dic_info->srhCache                           = NULL;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        ret = 1;
        break;


    case WFC_DIC_TYPE_PARSE:    /* 分割辞書 */
        /* 分割辞書は2つ以上ロードしない */
        tmp_dic_info = &(dicsetinfo->parse_dicset.dic[0]);
        if (tmp_dic_info->handle != NULL) {
            ret = 0;
            break;
        }

        /* 同一ファイルがロード済みか検索する */
        tmp_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (tmp_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(tmp_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, tmp_dic_info->handle, WFC_DIC_RESTORE_OFF, size);
                if (ret < 0) {
                    wfc_sys_free(tmp_dic_info->handle, wfc->func_allocator);
                    tmp_dic_info->handle = NULL;
                }
            } else {
                tmp_dic_info->handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* 辞書セットロード情報を保存 */
            wfc_i_add_file(wfc, confinfo->dicname, tmp_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }
        tmp_dic_info->type = NJ_DIC_H_TYPE_NORMAL;
        tmp_dic_info->limit = 0;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        tmp_dic_info->add_info[0]                        = NULL;
        tmp_dic_info->add_info[1]                        = NULL;
        if (confinfo->cache_flg == 1) {
            tmp_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            tmp_dic_info->srhCache = NULL;
        }
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;

        /* 分割辞書ロード済み */
        dicsetinfo->parse_dic_flg = 1;
        ret = 1;
        break;

    case WFC_DIC_TYPE_PAIR_LIST:    /* 組み合わせリスト辞書 */
        /* 組み合わせリスト辞書は2つ以上ロードしない */
        tmp_dic_info = &(dicsetinfo->parse_dicset.dic[1]);
        if (tmp_dic_info->handle != NULL) {
            ret = 0;
            break;
        }

        /* 同一ファイルがロード済みか検索する */
        tmp_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (tmp_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(tmp_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, tmp_dic_info->handle, WFC_DIC_RESTORE_OFF, size);
                if (ret < 0) {
                    wfc_sys_free(tmp_dic_info->handle, wfc->func_allocator);
                    tmp_dic_info->handle = NULL;
                }
            } else {
                tmp_dic_info->handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* 辞書セットロード情報を保存 */
            wfc_i_add_file(wfc, confinfo->dicname, tmp_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }
        tmp_dic_info->type = NJ_DIC_H_TYPE_NORMAL;
        tmp_dic_info->limit = 0;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        tmp_dic_info->add_info[0]                        = NULL;
        tmp_dic_info->add_info[1]                        = NULL;
        tmp_dic_info->srhCache = NULL;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;

        /* 組み合わせリスト辞書ロード済み */
        dicsetinfo->pair_list_dic_flg = 1;
        ret = 1;
        break;

    case WFC_DIC_TYPE_ALPHABET:    /* PinYin用英字辞書 */
        if (dicsetinfo->alphabet_dic_cnt >= NJ_MAX_DIC) {
            /* 例外時のエラーチェック追加 */
            ret = 0; /*NCH*/
            break; /*NCH*/
        }
        tmp_dic_info = &(dicsetinfo->alphabet_dicset.dic[dicsetinfo->alphabet_dic_cnt]);

        /* 同一ファイルがロード済みか検索する */
        tmp_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (tmp_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(tmp_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, tmp_dic_info->handle, WFC_DIC_RESTORE_OFF, size);
                if (ret < 0) {
                    wfc_sys_free(tmp_dic_info->handle, wfc->func_allocator);
                    tmp_dic_info->handle = NULL;
                }
            } else {
                tmp_dic_info->handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* 辞書セットロード情報を保存 */
            wfc_i_add_file(wfc, confinfo->dicname, tmp_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }
        tmp_dic_info->type = NJ_DIC_H_TYPE_NORMAL;
        tmp_dic_info->limit = 0;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        tmp_dic_info->add_info[0]                        = NULL;
        tmp_dic_info->add_info[1]                        = NULL;
        if (confinfo->cache_flg == 1) {
            tmp_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            tmp_dic_info->srhCache = NULL;
        }
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;

        /* 通常辞書セットに辞書情報をコピーし、辞書セットロード情報を更新 */
        *nj_dic_info = dicsetinfo->alphabet_dicset.dic[dicsetinfo->alphabet_dic_cnt];
        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        }
        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        dicsetinfo->alphabet_dic_cnt++;
        ret = 1;
        break;

    case WFC_DIC_TYPE_CONNECTION:    /* 文字繋がり頻度辞書 */
        /* 文字繋がり頻度辞書は2つ以上ロードしない */
        tmp_dic_info = &(dicsetinfo->connection_dicset.dic[0]);
        if (tmp_dic_info->handle != NULL) {
            ret = 0;
            break;
        }

        /* 同一ファイルがロード済みか検索する */
        tmp_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (tmp_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(tmp_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, tmp_dic_info->handle, WFC_DIC_RESTORE_OFF, size);
                if (ret < 0) {
                    wfc_sys_free(tmp_dic_info->handle, wfc->func_allocator);
                    tmp_dic_info->handle = NULL;
                }
            } else {
                tmp_dic_info->handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* 辞書セットロード情報を保存 */
            wfc_i_add_file(wfc, confinfo->dicname, tmp_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }
        tmp_dic_info->type = NJ_DIC_H_TYPE_NORMAL;
        tmp_dic_info->limit = 0;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]   = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]  = NULL;
        tmp_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        tmp_dic_info->add_info[0]                        = NULL;
        tmp_dic_info->add_info[1]                        = NULL;
        /* キャッシュは不要 */
        tmp_dic_info->srhCache = NULL;
        /* 辞書頻度は固定でも問題ないが念のためconfの値を使用 */
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        tmp_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;

        /* 文字繋がり頻度辞書ロード済み */
        dicsetinfo->connection_dic_flg = 1;
        ret = 1;
        break;

    case WFC_DIC_TYPE_CATEGORY_RULE:    /* カテゴリルール辞書 */
        /* カテゴリルール辞書は2つ以上ロードしない */
        if (dicsetinfo->category_handle != NULL) {
            ret = 0;
            break;
        }

        /* 同一ファイルがロード済みか検索する */
        dicsetinfo->category_handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (dicsetinfo->category_handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(dicsetinfo->category_handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, dicsetinfo->category_handle, WFC_DIC_RESTORE_OFF, size);
                if (ret < 0) {
                    wfc_sys_free(dicsetinfo->category_handle, wfc->func_allocator);
                    dicsetinfo->category_handle = NULL;
                }
            } else {
                dicsetinfo->category_handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* 辞書セットロード情報を保存 */
            wfc_i_add_file(wfc, confinfo->dicname, dicsetinfo->category_handle, NJ_DIC_H_TYPE_NORMAL);
        }
        ret = 1;
        break;

    case WFC_DIC_TYPE_NORMAL:    /* 通常辞書 */
    default:
        /* 同一ファイルがロード済みか検索する */
        nj_dic_info->handle = wfc_i_use_file(wfc, confinfo->dicname);

        /* 同一ファイルをロードしていなかった場合 */
        if (nj_dic_info->handle == NULL) {
            size = wfc_com_read_binary(wfc, confinfo->dicname, &(nj_dic_info->handle));
            if (size > 0) {
                /* 辞書領域をチェックする */
                ret = njx_check_dic(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, WFC_DIC_RESTORE_OFF, size);

                if (ret < 0) {
                    wfc_sys_free(nj_dic_info->handle, wfc->func_allocator);
                    nj_dic_info->handle = NULL;
                }
            } else {
                nj_dic_info->handle = NULL;
                ret = (-1);
            }

            /* ファイルのロードが失敗した場合、もしくは不正辞書の場合は処理中断 */
            if (ret < 0) {
                break;
            }
            /* ファイルロード情報を追加する */
            wfc_i_add_file(wfc, confinfo->dicname, nj_dic_info->handle, NJ_DIC_H_TYPE_NORMAL);
        }
        nj_dic_info->type = NJ_DIC_H_TYPE_NORMAL;
        nj_dic_info->limit = confinfo->startlen;

        /* 拡張インデックス領域、付加情報領域のルートパスを設定 */
        if (((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname2, confinfo->exareaname2)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname3, confinfo->exareaname3)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname4, confinfo->exareaname4)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo1, confinfo->addinfo1)) < 0) ||
            ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->addinfo2, confinfo->addinfo2)) < 0)) {
            /* [ルートパス + ファイルパス]設定でErrorが発生したため、ロードしたファイルを解放して終了 */
            wfc_i_unused_file(wfc, nj_dic_info->handle);
            wfc_i_free_file(wfc);
            break;
        }

        /* 頻度学習領域 */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname1) <=0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
        } else {
            if (NJ_GET_DIC_TYPE(nj_dic_info->handle) == NJ_DIC_TYPE_EXT_YOMINASI) {
                /* 拡張読み無し予測辞書 */
                /* 頻度学習領域に読み込み専用データルートパスを設定 */
                if ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_READ_ONLY, confinfo->exareaname1, confinfo->exareaname1)) < 0) {
                    /* [ルートパス + ファイルパス]設定でErrorが発生したため、ロードしたファイルを解放して終了 */
                    wfc_i_unused_file(wfc, nj_dic_info->handle);
                    wfc_i_free_file(wfc);
                    break;
                }

                wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT], confinfo->exareaname1);

                /* 同一ファイルがロード済みか検索する */
                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, confinfo->exareaname1);

                /* 同一ファイルをロードしていなかった場合 */
                if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
                    ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname1, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]));

                    if (ext_area_size <= 0) {
                        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                            wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                        }
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname1, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            } else {
                /* 頻度学習領域に書き込み可能データルートパスを設定 */
                if ((ret = wfc_i_set_root_path(&(wfc->load_info), WFC_ROOT_PATH_TYPE_WRITABLE, confinfo->exareaname1, confinfo->exareaname1)) < 0) {
                    /* [ルートパス + ファイルパス]設定でErrorが発生したため、ロードしたファイルを解放して終了 */
                    wfc_i_unused_file(wfc, nj_dic_info->handle);
                    wfc_i_free_file(wfc);
                    break;
                }
                ret = njx_get_ext_area_size(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, (WFC_UINT32*)&ext_area_size);
                if (ret <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                } else {
                    wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT], confinfo->exareaname1);

                    /* 同一ファイルがロード済みか検索する */
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = wfc_i_use_file(wfc, confinfo->exareaname1);

                    /* 同一ファイルをロードしていなかった場合 */
                    if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == NULL) {
                        /* 頻度学習領域ファイルをロードする */
                        ext_area_size_tmp = wfc_com_read_binary(wfc, confinfo->exareaname1, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT]));

                        /* ファイルのロードが失敗した場合、ファイルサイズが異なる場合、新規で頻度学習領域を作成する */
                        if ((ext_area_size_tmp < 0) || (ext_area_size_tmp != ext_area_size)) {
                            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                                wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                            }

                            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = (NJ_VOID *)wfc_sys_malloc(ext_area_size, wfc->func_allocator);
                            ret = njx_init_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle,
                                                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], ext_area_size);
                            if (ret > 0) {
                                /* 正常に初期化成功 */
                            } else {
                                if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                                    wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                                }
                            }
                        }
                        ret = njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle,
                                                 nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], ext_area_size, NJ_TYPE_EXT_AREA_DEFAULT);
                        if (ret <= 0) {
                            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
                                wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], wfc->func_allocator);
                                nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] = NULL;
                            }
                        } else {
                            /* ファイルロード情報を追加する */
                            wfc_i_add_file(wfc, confinfo->exareaname1, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT], NJ_DIC_H_TYPE_NORMAL);
                        }
                    }
                }
            }
        }

        /* 文字入力用拡張インデックス */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname2) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_INPUT], confinfo->exareaname2);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = wfc_i_use_file(wfc, confinfo->exareaname2);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname2, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle,
                                           nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], ext_area_size, NJ_TYPE_EXT_AREA_INPUT) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname2, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_INPUT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 形態素解析用拡張インデックス */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname3) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_MORPHO], confinfo->exareaname3);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = wfc_i_use_file(wfc, confinfo->exareaname3);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname3, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle,
                                           nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], ext_area_size, NJ_TYPE_EXT_AREA_MORPHO) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname3, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_MORPHO], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 入力補正データ */
        if ((nj_dic_info->handle == NULL) || (wfc_sys_strlen(confinfo->exareaname4) <= 0)) {
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
        } else {
            wfc_sys_strcpy(dicprop->name_ext_area[NJ_TYPE_EXT_AREA_CORRECT], confinfo->exareaname4);

            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = wfc_i_use_file(wfc, confinfo->exareaname4);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] == NULL) {
                ext_area_size = wfc_com_read_binary(wfc, confinfo->exareaname4, (NJ_UINT8**)&(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT]));

                if (ext_area_size <= 0) {
                    nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
                } else {
                    if (njx_check_ext_area(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle,
                                           nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], ext_area_size, NJ_TYPE_EXT_AREA_CORRECT) <= 0) {
                        wfc_sys_free(nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], wfc->func_allocator);
                        nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->exareaname4, (WFC_UINT8 *)nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_CORRECT], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 付加情報1 */
        if (wfc_sys_strlen(confinfo->addinfo1) <= 0) {
            nj_dic_info->add_info[0] = NULL;
        } else {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[0] = wfc_i_use_file(wfc, confinfo->addinfo1);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[0] == NULL) {
                size = wfc_com_read_binary(wfc, confinfo->addinfo1, (NJ_UINT8**)&(nj_dic_info->add_info[0]));
                if (size <= 0) {
                    nj_dic_info->add_info[0] = NULL;
                } else {
                    if (njx_check_additional_info(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, nj_dic_info->add_info[0], size) < 0) {
                        wfc_sys_free(nj_dic_info->add_info[0], wfc->func_allocator);
                        nj_dic_info->add_info[0] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->addinfo1, (WFC_UINT8 *)nj_dic_info->add_info[0], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }

        /* 付加情報2 */
        if (wfc_sys_strlen(confinfo->addinfo2) <= 0) {
            nj_dic_info->add_info[1] = NULL;
        } else {
            /* 同一ファイルがロード済みか検索する */
            nj_dic_info->add_info[1] = wfc_i_use_file(wfc, confinfo->addinfo2);

            /* 同一ファイルをロードしていなかった場合 */
            if (nj_dic_info->add_info[1] == NULL) {
                size = wfc_com_read_binary(wfc, confinfo->addinfo2, (NJ_UINT8**)&(nj_dic_info->add_info[1]));
                if (size <= 0) {
                    nj_dic_info->add_info[1] = NULL;
                } else {
                    if (njx_check_additional_info(&(wfc->iwnn), NJ_DIC_H_TYPE_NORMAL, nj_dic_info->handle, nj_dic_info->add_info[1], size) < 0) {
                        wfc_sys_free(nj_dic_info->add_info[1], wfc->func_allocator);
                        nj_dic_info->add_info[1] = NULL;
                    } else {
                        /* ファイルロード情報を追加する */
                        wfc_i_add_file(wfc, confinfo->addinfo2, (WFC_UINT8 *)nj_dic_info->add_info[1], NJ_DIC_H_TYPE_NORMAL);
                    }
                }
            }
        }
        if (confinfo->cache_flg == 1) {
            nj_dic_info->srhCache = (NJ_SEARCH_CACHE *)wfc_sys_malloc(sizeof(NJ_SEARCH_CACHE), wfc->func_allocator);
        } else {
            nj_dic_info->srhCache = NULL;
        }
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].base = confinfo->h_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_HENKAN].high = confinfo->h_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].base = confinfo->y_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_YOSOKU].high = confinfo->y_freq_high;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].base = confinfo->m_freq_base;
        nj_dic_info->dic_freq[NJ_MODE_TYPE_MORPHO].high = confinfo->m_freq_high;
        if (nj_dic_info->ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) {
            if (NJ_GET_DIC_TYPE(nj_dic_info->handle) == NJ_DIC_TYPE_EXT_YOMINASI) {
                *p_extarea_type = WFC_EXT_TYPE_EXYOMI_CONNECT;
            } else {
                *p_extarea_type = WFC_EXT_TYPE_FREQ_LEARN;
            }
        }
        ret = 1;
        break;
    }

    return ret;
}


/**
 * @brief 指定ファイル使用関数
 *
 * <b>処理内容</b>
 *  - 指定ファイルのロードチェックを行い、使用カウントを増やす。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *filename     ファイル名
 *
 * @retval   NULL以外   ロード済みファイルポインタ
 * @retval   NULL       未ロード
 *
 */
static WFC_UINT8* wfc_i_use_file(WFC_CLASS *wfc, WFC_UINT8 *filename) {
    WFC_UINT16 loop_cnt;    /* ループ処理用 */

    /* 同一ファイルがロード済みか検索する */
    for (loop_cnt = 0; loop_cnt < wfc->load_info.load_file_cnt; loop_cnt++) {
        /* 同一ファイルをロードしていた場合 */
        if (wfc_sys_strcmp(filename, wfc->load_info.load_files[loop_cnt].path) == 0) {
            wfc->load_info.load_files[loop_cnt].use_cnt++;
            return wfc->load_info.load_files[loop_cnt].addr;
        }
    }
    return NULL;
}


/**
 * @brief ファイルロード情報追加関数
 *
 * <b>処理内容</b>
 *  - ファイルロード情報を追加する。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *filename     ファイル名
 * @param[in]        *fileaddr     ファイルアドレス
 * @param[in]        filetype      ファイルタイプ
 *
 * @retval    戻り値無し
 *
 */
static WFC_VOID wfc_i_add_file(WFC_CLASS *wfc, WFC_UINT8 *filename, WFC_UINT8 *fileaddr, WFC_UINT8 filetype) {

    /* 辞書セットロード情報を保存 */
    wfc_sys_strncpy(wfc->load_info.load_files[wfc->load_info.load_file_cnt].path, filename, sizeof(wfc->load_info.load_files[wfc->load_info.load_file_cnt].path));
    wfc->load_info.load_files[wfc->load_info.load_file_cnt].addr = fileaddr;
    wfc->load_info.load_files[wfc->load_info.load_file_cnt].use_cnt++;
    wfc->load_info.load_files[wfc->load_info.load_file_cnt].type = filetype;
    wfc->load_info.load_file_cnt++;
}


/**
 * @brief 指定ファイル不使用関数
 *
 * <b>処理内容</b>
 *  - 指定ファイルの使用カウントを減らす。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 * @param[in]        *fileaddr     ファイルアドレス
 *
 * @retval    戻り値無し
 *
 */
static WFC_VOID wfc_i_unused_file(WFC_CLASS *wfc, WFC_UINT8 *fileaddr) {
    WFC_UINT16 loop_cnt;    /* ループ処理用 */

    /* 他でも使用しているか検索する */
    for (loop_cnt = 0; loop_cnt < wfc->load_info.load_file_cnt; loop_cnt++) {
        if (fileaddr == wfc->load_info.load_files[loop_cnt].addr) {
            wfc->load_info.load_files[loop_cnt].use_cnt--;
            break;
        }
    }
}


/**
 * @brief ファイル解放関数
 *
 * <b>処理内容</b>
 *  - ファイルの解放処理を行う。
 *
 * @param[in,out]    *wfc_class    WFC_CLASS領域のポインタ
 *
 * @retval    戻り値無し
 *
 */
static WFC_VOID wfc_i_free_file(WFC_CLASS *wfc) {
    WFC_UINT16 loop_cnt, i;    /* ループ処理用         */
    WFC_UINT16 total_file;     /* ロード済みファイル数 */

    /* ロード済みファイル数 */
    total_file = wfc->load_info.load_file_cnt;

    /* 解放 */
    for (loop_cnt = 0; loop_cnt < total_file; loop_cnt++) {
        if (wfc->load_info.load_files[loop_cnt].use_cnt == 0) {
            if (wfc->load_info.load_files[loop_cnt].type == NJ_DIC_H_TYPE_ON_STORAGE) {
                /* ストレージ辞書 */
                wfc_sys_fclose((WFC_FILE *)((NJ_STORAGE_DIC_INFO*)(wfc->load_info.load_files[loop_cnt].addr))->filestream);
                if (((NJ_STORAGE_DIC_INFO*)(wfc->load_info.load_files[loop_cnt].addr))->cache_area[0] != NULL) {
                    wfc_sys_free(((NJ_STORAGE_DIC_INFO*)(wfc->load_info.load_files[loop_cnt].addr))->cache_area[0], wfc->func_allocator);
                }
            } else {
                /* ストレージ辞書以外 */
                wfc_sys_free(wfc->load_info.load_files[loop_cnt].addr, wfc->func_allocator);
            }
            wfc->load_info.load_file_cnt--;
            wfc_sys_memset(&wfc->load_info.load_files[loop_cnt], 0x00, sizeof(wfc->load_info.load_files[loop_cnt]));
        }
    }

    /* 配列を詰める */
    for (loop_cnt = 0; loop_cnt < total_file; loop_cnt++) {
        if (wfc->load_info.load_files[loop_cnt].use_cnt == 0) {
            for (i = loop_cnt + 1; i < total_file; i++) {
                if (wfc->load_info.load_files[i].use_cnt != 0) {
                    /* 詰める */
                    wfc->load_info.load_files[loop_cnt] = wfc->load_info.load_files[i];
                    /* クリア */
                    wfc_sys_memset(&wfc->load_info.load_files[i], 0x00, sizeof(wfc->load_info.load_files[i]));
                    break;
                }
            }
        }
    }
}

/**
 * @brief ファイルロード情報 存在確認関数
 *
 * <b>処理内容</b>
 *  - ロード済みファイル情報に指定の辞書ハンドルが存在するか確認する。
 *
 * @param[in]    *wfc           WFC_CLASS領域のポインタ
 * @param[in]    *dic_handle    辞書ハンドル
 *
 * @retval    =1    存在する
 * @retval    =0    存在しない
 *
 */
static WFC_INT16 wfc_i_exists_handle(WFC_CLASS *wfc, WFC_UINT8 *dic_handle) {
    WFC_UINT16 loop_cnt;

    for (loop_cnt = 0; loop_cnt < wfc->load_info.load_file_cnt; loop_cnt++) {
        if (wfc->load_info.load_files[loop_cnt].addr == dic_handle) {
            /* ファイルロード情報に存在 */
            return 1;
        }
    }
    return 0;
}

/**
 * @brief 辞書セーブ関数
 *
 * <b>処理内容</b>
 *  - 指定辞書の保存処理を行う。
 *
 * @param[in]    *wfc           WFC_CLASS領域のポインタ
 * @param[in]    *dicsetinfo    辞書セット別辞書設定
 * @param[in]     mkdir         フォルダ作成フラグ
 *
 * @retval    =0    正常
 * @retval    <0    異常
 *
 */
static WFC_INT16 wfc_i_save_dictionary(WFC_CLASS *wfc, WFC_DIC_SET_INFO *dicsetinfo, WFC_UINT8 mkdir) {
    WFC_UINT32 extarea_size = 0;/* 拡張領域サイズ */
    WFC_INT16  ret = 0;         /* 関数戻り値     */
    WFC_UINT8  i;               /* ループ処理用   */

    /* ユーザ辞書を保存する */
    if (dicsetinfo->user_dic_idx >= 0) {
        ret = wfc_com_write_binary(dicsetinfo->dicprops[dicsetinfo->user_dic_idx].name,
                                   dicsetinfo->dicset.dic[dicsetinfo->user_dic_idx].handle,
                                   dicsetinfo->user_dic_size, mkdir);
        if (ret < 0) {
            /* ファイルパス指定なしの場合の保存失敗は異常としない */
            if (dicsetinfo->dicprops[dicsetinfo->user_dic_idx].default_name == 1) {
                ret = 0;
            }
            return ret;
        }
    }
    /* 学習辞書を保存する */
    if (dicsetinfo->learn_dic_idx >= 0) {
        ret = wfc_com_write_binary(dicsetinfo->dicprops[dicsetinfo->learn_dic_idx].name,
                                   dicsetinfo->dicset.dic[dicsetinfo->learn_dic_idx].handle,
                                   dicsetinfo->learn_dic_size, mkdir);
        if (ret < 0) {
            /* ファイルパス指定なしの場合の保存失敗は異常としない */
            if (dicsetinfo->dicprops[dicsetinfo->learn_dic_idx].default_name == 1) {
                ret = 0;
            }
            return ret;
        }
    }
    /* 学習辞書(uniq)を保存する */
    if (dicsetinfo->learn_dic_uniq_idx >= 0) {
        ret = wfc_com_write_binary(dicsetinfo->dicprops[dicsetinfo->learn_dic_uniq_idx].name,
                                   dicsetinfo->dicset.dic[dicsetinfo->learn_dic_uniq_idx].handle,
                                   dicsetinfo->learn_dic_uniq_size, mkdir);
        if (ret < 0) {
            /* ファイルパス指定なしの場合の保存失敗は異常としない */
            if (dicsetinfo->dicprops[dicsetinfo->learn_dic_uniq_idx].default_name == 1) {
                ret = 0;
            }
            return ret;
        }
    }

    /* 拡張領域を保存する */
    for (i = 0; i < NJ_MAX_DIC; i++) {
        if (dicsetinfo->extarea_type[i] != WFC_EXT_TYPE_FREQ_LEARN) {
            continue;
        }

        if ((dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT] != NULL) &&
            (dicsetinfo->dicset.dic[i].handle == (NJ_DIC_HANDLE)njex_hrl_giji_dic)) {
            /* 品詞繋がり学習擬似辞書を保存する */
            njex_hrl_get_ext_area_size(&(wfc->iwnn), dicsetinfo->dicset.rHandle[NJ_MODE_TYPE_HENKAN], &extarea_size);
            ret = wfc_com_write_binary(dicsetinfo->dicprops[i].name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT],
                                       (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT], extarea_size, mkdir);
            if (ret < 0) {
                /* ファイルパス指定なしの場合の保存失敗は異常としない */
                if (dicsetinfo->dicprops[i].default_name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT] == 1) {
                    ret = 0;
                }
                return ret;
            }
        } else {
            /* 頻度学習領域を保存する */
            njx_get_ext_area_size(&(wfc->iwnn), dicsetinfo->dicset.dic[i].type, dicsetinfo->dicset.dic[i].handle, &extarea_size);
            ret = wfc_com_write_binary(dicsetinfo->dicprops[i].name_ext_area[NJ_TYPE_EXT_AREA_DEFAULT],
                                       (WFC_UINT8 *)dicsetinfo->dicset.dic[i].ext_area[NJ_TYPE_EXT_AREA_DEFAULT], extarea_size, mkdir);
            if (ret < 0) {
                return ret; /*NCH*/
            }
        }
    }

    return ret;
}


/**
 * @brief あいまい文字セットソート関数
 *
 * <b>処理内容</b>
 *  - あいまい文字セットを文字コード順にソートする
 *
 * @param[in,out]  charset  ソート対象あいまい文字セット
 */
static WFC_VOID wfc_i_sort_charset(NJ_CHARSET *charset) {
    NJ_CHAR *tmp_char;
    WFC_CHAR check_char;
    WFC_INT16 left, right;
    WFC_INT16 lstack[WFC_SORT_STACK_SIZE];
    WFC_INT16 rstack[WFC_SORT_STACK_SIZE];
    WFC_INT16 l, r, tmp_val;
    WFC_INT8 stack_ptr = 0;

    lstack[stack_ptr] = left  = 0;
    rstack[stack_ptr] = right = (charset->charset_count - 1);
    stack_ptr++;

    while (stack_ptr-- > 0) {
        l = left  = lstack[stack_ptr];
        r = right = rstack[stack_ptr];

        /* fromは必ず1文字なので、先頭要素のみ使用する */
        check_char = charset->from[(l + r) / 2][0];

        while (l < r) {
            while (charset->from[l][0] < check_char) {
                l++;
            }

            while (charset->from[r][0] > check_char) {
                r--;
            }

            if (l > r) {
                break;
            }

            /* fromとtoをセットで入れ換え */
            tmp_char         = charset->from[l];
            charset->from[l] = charset->from[r];
            charset->from[r] = tmp_char;
            tmp_char         = charset->to[l];
            charset->to[l]   = charset->to[r];
            charset->to[r]   = tmp_char;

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
 * @brief 辞書引きフィルター
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 */
static WFC_INT16 wfc_i_phase1_filter(NJ_CLASS *iwnn, NJ_PHASE1_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;
    WFC_DIC_SET_INFO *dicsetinfo;
    NJ_PHASE1_FILTER_IF wildcard_filter;
    NJ_PHASE1_FILTER_IF forward_filter;

    wfc = (WFC_CLASS*)message->option;
    dicsetinfo = wfc->active_dic_set_info;
    wildcard_filter = njex_get_phase1_filter_func(wfc->handwrite_area.wildcard_filter1);
    forward_filter = njex_get_phase1_filter_func(wfc->handwrite_area.forward_filter1);

    if (((forward_filter == NULL) || forward_filter(iwnn, message)) &&
        ((wildcard_filter == NULL) || wildcard_filter(iwnn, message)) &&
        ((dicsetinfo->dic_set_option.capitalize_flg == WFC_CAPITALIZE_OFF) ||
         wfc_conv_hash_filter(iwnn, message))) {
        return 1;
    }
    return 0;
}

/**
 * @brief 統合辞書フィルター
 *
 * @param[in]    *iwnn       解析情報クラス
 * @param[in]    *message    フィルターメッセージ
 *
 * @retval    =1    使用
 * @retval    =0    未使用
 */
static WFC_INT16 wfc_i_phase3_filter(NJ_CLASS *iwnn, NJ_PHASE3_FILTER_MESSAGE *message) {
    WFC_CLASS *wfc;
    NJ_PHASE3_FILTER_IF wildcard_filter;
    NJ_PHASE3_FILTER_IF forward_filter;

    wfc = (WFC_CLASS*)message->option;
    wildcard_filter = njex_get_phase3_filter_func(wfc->handwrite_area.wildcard_filter3);
    forward_filter = njex_get_phase3_filter_func(wfc->handwrite_area.forward_filter3);

    if (((forward_filter == NULL) || forward_filter(iwnn, message)) &&
        ((wildcard_filter == NULL) || wildcard_filter(iwnn, message))) {
        return 1;
    }
    return 0;
}

