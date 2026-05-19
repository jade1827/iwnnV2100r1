-------------------------------------------------------------------------------
                                                                 [CONFIDENTIAL]
                                                                   D-G5611V33-A

                          [iWnn Engine Package README]

                             Version 2.10.0 Release

      (C) Copyright OMRON DIGITAL Co., Ltd. 2010-2026 All Rights Reserved.
-------------------------------------------------------------------------------

    目次
        1.はじめに
        2.注意事項
        3.動作環境
        4.内容
        5.ファイル構成
        6.変更可能な定数
        7.コンパイル方法


1.はじめに
    本書では、iWnn の下記バージョンについて説明します。

        +---------------------+
        | iWnn Version 2.10.0 |
        +---------------------+


2.注意事項
    本 Version の注意事項は以下のとおりです。

    o 本パッケージに含まれているソースコードはすべて UTF-8 にて記述されています。
    o 本パッケージに含まれているテキストファイルはすべて UTF-8 にて記述されています。
    o 本パッケージに含まれているサンプルプログラムは、Windows11 でのみ動作確認をしております。


3.動作環境
    iWnnは、以下の環境で動作します。

    o 動作CPU
      ・32bit / 64bit CPU
      ・Little Endian CPU

    o 必要な変数型
      以下の変数型が環境に定義できる必要があります。
        typedef signed char    NJ_INT8;     /* 符号あり  8bit整数 */
        typedef unsigned char  NJ_UINT8;    /* 符号なし  8bit整数 */
        typedef signed short   NJ_INT16;    /* 符号あり 16bit整数 */
        typedef unsigned short NJ_UINT16;   /* 符号なし 16bit整数 */
        typedef signed long    NJ_INT32;    /* 符号あり 32bit整数 */
        typedef unsigned long  NJ_UINT32;   /* 符号なし 32bit整数 */

        typedef signed char    WFC_INT8;    /* 符号あり  8bit整数 */
        typedef unsigned char  WFC_UINT8;   /* 符号なし  8bit整数 */
        typedef signed short   WFC_INT16;   /* 符号あり 16bit整数 */
        typedef unsigned short WFC_UINT16;  /* 符号なし 16bit整数 */
        typedef signed long    WFC_INT32;   /* 符号あり 32bit整数 */
        typedef unsigned long  WFC_UINT32;  /* 符号なし 32bit整数 */


4.内容
    本パッケージには、以下の物が含まれています。

    ドキュメント
        o 本README (テキスト形式)
        o 変更履歴 (テキスト形式)
        o API マニュアル (PDF形式)
        o API マニュアル -WFC編- (PDF形式)
        o WFC辞書設定ファイル仕様 (テキスト形式)
        o 差別語・不快語対応指針書 (PDF形式)
        o カスタマイズ辞書作成ツールマニュアル (テキスト形式)
        o サンプルプログラムマニュアル -IWnnSample- (テキスト形式)
        o サンプルプログラムマニュアル -ConsoleSample- (テキスト形式)
        o NOTICEファイル (テキスト形式)

    ソースコード
        o 変換エンジンソース (C言語ファイル)
        o 拡張ソース (C言語ファイル)
        o WFCソース (C言語ファイル)
        o サンプルプログラムソース (C言語ファイル)


5.ファイル構成

    ファイル構成は、以下のとおりです。
    ※ ** は、記述言語を表します。

    ├README_**.txt                     - 本README (テキスト形式)
    ├ChangeLog_**.txt                  - 変更履歴 (テキスト形式)
    │
    ├doc/ ------------------------------ ドキュメント一式
    │  │
    │  ├API_Manual_**.pdf             - API マニュアル (PDF形式)
    │  ├WFC_API_Manual_**.pdf         - API マニュアル -WFC編- (PDF形式)
    │  ├Dtoa_Manual_**.txt            - カスタマイズ辞書作成ツールマニュアル (テキスト形式)
    │  ├SabetsugoFukaigo.pdf          - 差別語・不快語対応指針書 (PDF形式)
    │  ├SPEC.conf                     - WFC辞書設定ファイル仕様 (テキスト形式)
    │  ├Sample_Manual_**.txt          - サンプルプログラムマニュアル -IWnnSample- (テキスト形式)
    │  ├ConsoleSample_Manual_**.txt   - サンプルプログラムマニュアル -ConsoleSample- (テキスト形式)
    │  │
    │  └NOTICE/ ----------------------- 含まれるオープンソースライセンス
    │      └SimString/
    │          └NOTICE                - SimStringライセンス条項
    │
    ├src/ ------------------------------ iWnn ソースコード一式
    │  ├include/
    │  ├engine/
    │  └extension/ -------------------- 拡張ソースコード一式
    │      │
    │      ├giji/ --------------------- iWnn 擬似辞書
    │      │  │
    │      │  ├ex_giji.c             - 標準擬似候補作成用擬似辞書
    │      │  ├ex_predg.c            - 繋がり予測絞込検索用擬似辞書
    │      │  ├ex_nmcgiji.c          - 数字交じり変換擬似辞書
    │      │  ├ex_nmfgiji.c          - 数字繋がり予測擬似辞書
    │      │  ├ex_nmscgiji.c         - 数詞付き数字変換擬似辞書
    │      │  ├ex_hrlgiji.c          - 品詞繋がり学習擬似辞書
    │      │  ├ex_aipgiji.c          - AI予測用擬似辞書
    │      │  ├ex_cmpdg.c            - 複合語予測擬似辞書
    │      │  ├ex_rmngiji.c          - 残文字予測擬似辞書
    │      │  ├ex_nmscgiji_ZH.c      - 数詞付き数字変換擬似辞書(中国語用)
    │      │  ├ex_fzkgiji.c          - 助詞始まり用付属語擬似辞書
    │      │  ├ex_pcpgiji.c          - 助詞補完予測擬似辞書
    │      │  ├ex_smpgiji.c          - 記号交じり予測擬似辞書
    │      │  ├ex_ctrlconvg.c        - 不自然な変換抑制擬似辞書
    │      │  └ex_fepgiji.c          - 定型表現予測擬似辞書
    │      │
    │      └- filter/ ----------------- サンプルフィルタ関数
    │
    ├src_wfc/ -------------------------- WFC ソースコード一式
    │  ├include/
    │  └engine/
    │
    ├sample/ --------------------------- サンプルソースコード一式
    │  │
    │  ├win/ -------------------------- Windows 用ファイル一式
    │  │  └IWnnSample/
    │  │      ├IWnnSample.sln        - ソリューションファイル (Visual Studio 2019)
    │  │      ├IWnnSample.vcxproj    - プロジェクトファイル (Visual Studio 2019)
    │  │      ├IWnnSample.exe        - Windows用サンプルアプリケーション
    │  │      │                        (プロジェクトファイルによって作成したオブジェクト)
    │  │      │
    │  │      ├bom.bat               - BOM付与ファイル
    │  │      │                        ※ビルド前に実行してください。
    │  │      │
    │  │      ├dic/                  - 辞書フォルダ
    │  │      │                        ※本フォルダへ辞書をコピーしてください。
    │  │      │
    │  │      ├conf/                 - 各言語毎の辞書読込設定ファイル一式
    │  │      ├res/                  - リソースファイル一式
    │  │      ├bmp/                  - キーボードデータファイル一式
    │  │      └rewrite/              - 学習辞書、ユーザ辞書、頻度学習データ 保存フォルダ
    │  │
    │  └linux/ ------------------------ Linux 用ファイル一式
    │      └ConsoleSample/
    │          ├Makefile              - Makefile
    │          ├dic/                  - 辞書フォルダ
    │          │                        ※本フォルダへ辞書をコピーしてください。
    │          │
    │          ├conf/                 - 各言語毎の辞書読込設定ファイル一式
    │          └rewrite/              - 学習辞書、ユーザ辞書、頻度学習データ 保存フォルダ
    │
    └tool/ ----------------------------- ツール一式
        └dtoa/
            ├conf                      - 辞書作成用設定ファイル
            └dtoa.exe                  - カスタマイズ辞書作成ツール


6.変更可能な定数

    src\include\nj_lib.h に以下の変更可能な定数が含まれています。
    実機の環境に応じて、変更してください。

    NJ_UINT32, NJ_INT32, NJ_UINT16, NJ_INT16, NJ_UINT8, NJ_UINT8, NJ_CHAR
      データ型によって typedef の定義を変更してください。

    NJ_MAX_DIC                          最大辞書マウント数
    NJ_MAX_ADDITIONAL_INFO              最大付加情報マウント数
    NJ_MAX_LEN                          最大変換読み文字列長
    NJ_MAX_RESULT_LEN                   最大変換候補文字列長
    NJ_MAX_ADDITIONAL_LEN               最大付加情報文字配列長
    NJ_MAX_USER_LEN                     ユーザ辞書最大単語登録読み文字列長
    NJ_MAX_USER_KOUHO_LEN               ユーザ辞書最大単語登録候補文字列長
    NJ_MAX_USER_ADDITIONAL_LEN          ユーザ辞書最大単語登録付加情報文字列長
    NJ_MAX_USER_COUNT                   ユーザ辞書最大単語登録数
    NJ_MAX_CANDIDATE                    最大候補取得数
    NJ_MAX_FZK_LEN                      最大付属語解析文字数
    NJ_MAX_GET_RESULTS                  同読み候補最大品詞解析数
    MM_MAX_MORPHO_LEN                   最大形態素解析文字列長
    NJ_MAX_CHARSET                      あいまい文字最大登録数
    NJ_SEARCH_CACHE_SIZE                最大キャッシュ領域長
    NJ_CACHE_VIEW_CNT                   あいまい候補表示切替件数
    NJ_CORRECT_WORK_SIZE                入力補正解析作業領域サイズ
    NJ_MAX_RENBUN_CANDIDATE             連文節変換候補最大取得数
    NJC_MAX_WORK_PHRASE                 作業用最大変換文節数
    NJ_CAT_PRIORITY_RESERVED_DAILY_BIT  日常生活表現予約カテゴリの使用bit数


7.コンパイル方法

    アプリケーションソースコードと共に、src ディレクトリ以下のソースコードならびに
    インクルードファイルをコンパイルしてください。

    コンパイルオプション
    NJ_ADD_STATE_TYPE2              状況設定バイアス値自動更新オプション
                                    状況設定バイアス値をiWnn内部で自動更新される場合は、
                                    本オプションを指定してください。

    NJ_OPT_EN_STATE                 多言語(英語)状況設定利用オプション
                                    英語を利用する場合に適した状況設定を使いたい場合に指定してください。
                                    ※本オプションを指定した場合は、
                                      default_state_calc_parameter_en_south 南半球用
                                      default_state_calc_parameter_en_north 北半球用
                                      が利用されるように状況設定を設定して、状況設定API を呼び出してください。

    NJ_OPT_ZHCN_STATE               多言語(中国語<簡体字>)状況設定利用オプション
                                    中国語<簡体字>を利用する場合に適した状況設定を使いたい場合に指定してください。
                                    ※本オプションを指定した場合は、default_state_calc_parameter_zhcn が
                                      利用されるように状況設定を設定して、状況設定API を呼び出してください。

    NJ_OPT_ES_STATE                 多言語(スペイン語)状況設定利用オプション
                                    スペイン語を利用する場合に適した状況設定を使いたい場合に指定してください。
                                    ※本オプションを指定した場合は、
                                      default_state_calc_parameter_es_south 南半球用
                                      default_state_calc_parameter_es_north 北半球用
                                      が利用されるように状況設定を設定して、状況設定API を呼び出してください。

    NJ_OPT_DIC_STORAGE              ストレージ辞書機能使用オプション
                                    ストレージ辞書機能を使用する場合は、本オプションを指定してください。

    NJ_CONVERT_KATA_TO_HIRA_VU_KATA 分かち書き使用時出力文字種類オプション "ヴ"
                                    "ヴ"の分かち書き結果の文字種を"ヴ"で出力したい場合に指定してください。
                                    指定しない場合、"う゛"で出力されます。

    NJ_CONVERT_KATA_TO_HIRA_VU_HIRA 分かち書き使用時出力文字種類オプション "ゔ"
                                    "ヴ"の分かち書き結果の文字種を"ゔ"で出力したい場合に指定してください。
                                    指定しない場合、"う゛"で出力されます。

-------------------------------------------------------------------------------
