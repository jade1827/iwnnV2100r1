/*********************************************************
 (C) OMRON DIGITAL CO., Ltd. 2001-2025 All Right Reserved
**********************************************************/
//////////////////////////////////////////////////////
// ローマ字かな変換テーブル(MS-IME風)
//    このテーブルは、[入力方式]ローマ字入力を選択した
//    場合に、入力されたローマ字からかな文字に変換する
//    際に使用される。

#ifndef _ROMKAN_H_
#define _ROMKAN_H_

/*
 * 同文字が続いた場合に、２文字目以降のローマ字の組合せが
 * 下記romkan_tableに合致した場合に、先頭に付加されるひらがな
 * ex) sakka-  => さっかー
 *                  ~~
 */
#define MWNN_ROMKAN_MAX_ROME	5
#define MWNN_ROMKAN_MAX_KANA	5
struct ROMKAN_TABLE {
    CString rome;	// 変換元ローマ字組合せ
    CString kana;	// 変換結果かな文字

    ROMKAN_TABLE(const char *r, const char *k) : rome(r), kana(k) {};
} ;


#endif /* _ROMKAN_H_ */
