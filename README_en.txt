-------------------------------------------------------------------------------
                                                                 [CONFIDENTIAL]
                                                                   D-G5611V33-A

                          [iWnn Engine Package README]

                             Version 2.10.0 Release

      (C) Copyright OMRON DIGITAL Co., Ltd. 2010-2026 All Rights Reserved.
-------------------------------------------------------------------------------

    Contents
        1. Introduction
        2. Notice
        3. Operating environment
        4. Contents
        5. File constitution
        6. Changeable constant number
        7. Compilation


1. Introduction
    This README explains the following version of iWnn.

        +---------------------+
        | iWnn Version 2.10.0 |
        +---------------------+


2. Notice
    The notes for this version are as follows:

    o All source code in this package are written in UTF-8.
    o All text files in this package are written in UTF-8.
    o The sample programs in this package have been tested only on Windows 11.


3. Operating environment
    iWnn operates in the following environments.

    o Operation CPU
      - 32bit / 64bit CPU
      - Little Endian CPU

    o Required Variable Types
      The following variable types must be defined in the environment.
        typedef signed char    NJ_INT8;     /* signed    8bit integer */
        typedef unsigned char  NJ_UINT8;    /* unsigned  8bit integer */
        typedef signed short   NJ_INT16;    /* signed   16bit integer */
        typedef unsigned short NJ_UINT16;   /* unsigned 16bit integer */
        typedef signed long    NJ_INT32;    /* signed   32bit integer */
        typedef unsigned long  NJ_UINT32;   /* unsigned 32bit integer */

        typedef signed char    WFC_INT8;    /* signed    8bit integer */
        typedef unsigned char  WFC_UINT8;   /* unsigned  8bit integer */
        typedef signed short   WFC_INT16;   /* signed   16bit integer */
        typedef unsigned short WFC_UINT16;  /* unsigned 16bit integer */
        typedef signed long    WFC_INT32;   /* signed   32bit integer */
        typedef unsigned long  WFC_UINT32;  /* unsigned 32bit integer */


4. Contents
    This package includes the following items.

    Document
        o This README (TXT)
        o Change history (TXT)
        o API Manual (PDF)
        o API Manual -WFC edition- (PDF)
        o Dictionary setting file specifications for WFC (TXT)
        o Customized dictionary creation tool Manual (TXT)
        o Indicator book for discrimination word / harsh word (PDF)
        o Sample Program Manual -IWnnSample- (TXT)
        o Sample Program Manual -ConsoleSample- (TXT)
        o NOTICE file (TXT)

    Library
        o Engine source code (c file)
        o Extension source code (c file)
        o WFC source code (c file)
        o Sample program source code (c file)


5. File constitution

    The file composition is as follows.
    # ** denotes the description language.

    ├README_**.txt                     - This README (TXT)
    ├ChangeLog_**.txt                  - Change history (TXT)
    │
    ├doc/ ------------------------------ Document set
    │  │
    │  ├API_Manual_**.pdf             - API Manual (PDF)
    │  ├WFC_API_Manual_**.pdf         - API Manual -WFC edition- (PDF)
    │  ├Dtoa_Manual_**.txt            - Customized Dictionary Make tool Manual (TXT)
    │  ├SabetsugoFukaigo.pdf          - Indicator book for discrimination word / harsh word (PDF)
    │  ├SPEC.conf                     - Dictionary setting file specifications for WFC (TXT)
    │  ├Sample_Manual_**.txt          - Sample Program Manual -IWnnSample- (TXT)
    │  ├ConsoleSample_Manual_**.txt   - Sample Program Manual -ConsoleSample- (TXT)
    │  │
    │  └NOTICE/ ----------------------- Including open source licenses
    │      └SimString/
    │          └NOTICE                - SimString's License
    │
    ├src/ ------------------------------ iWnn source code set
    │  ├include/
    │  ├engine/
    │  └extension/ -------------------- Extension source code files
    │      │
    │      ├giji/ --------------------- iWnn pseudo (GIJI) dictionary
    │      │  │
    │      │  ├ex_giji.c             - Standard Pseudo (GIJI) Candidate Dictionary
    │      │  ├ex_predg.c            - Standard Link Prediction Limit Search
    │      │  ├ex_nmcgiji.c          - Numeral Phrase Dictionary
    │      │  ├ex_nmfgiji.c          - Counter Word Link Prediction Dictionary
    │      │  ├ex_nmscgiji.c         - Number with Numeral Dictionary
    │      │  ├ex_hrlgiji.c          - Part of Speech Link Learning Dictionary
    │      │  ├ex_aipgiji.c          - AI Prediction Dictionary
    │      │  ├ex_cmpdg.c            - Compound Word Prediction Dictionary
    │      │  ├ex_rmngiji.c          - Remain Prediction Dictionary
    │      │  ├ex_nmscgiji_ZH.c      - Number with Numeral Dictionary (For Chinese)
    │      │  ├ex_fzkgiji.c          - Ancillary Words Dictionary
    │      │  ├ex_pcpgiji.c          - Particle Complement Prediction Dictionary
    │      │  ├ex_smpgiji.c          - Symbol Mixed Prediction Dictionary
    │      │  ├ex_ctrlconvg.c        - Suppression of unnatural segment conversion Dictionary
    │      │  └ex_fepgiji.c          - Fixed Expression Prediction Dictionary
    │      │
    │      └- filter/ ----------------- Sample filter module
    │
    ├src_wfc/ -------------------------- WFC source code set
    │  ├include/
    │  └engine/
    │
    ├sample/ --------------------------- Sample source code set
    │  │
    │  ├win/ -------------------------- Set of files for Windows
    │  │  └IWnnSample/
    │  │      ├IWnnSample.sln        - Solution file (Visual Studio 2019)
    │  │      ├IWnnSample.vcxproj    - Project file (Visual Studio 2019)
    │  │      ├IWnnSample.exe        - Sample Application for Windows
    │  │      │                        (Object created by this project file)
    │  │      │
    │  │      ├bom.bat               - File to add BOM
    │  │      │                        # Execute this file, before build this sample.
    │  │      │
    │  │      ├dic/                  - Dictionary folder
    │  │      │                        # Place dictionary files in this folder.
    │  │      │
    │  │      ├conf/                 - Dictionary loading configuration file for each language
    │  │      ├res/                  - Resource files
    │  │      ├bmp/                  - Keyboard bitmap files
    │  │      └rewrite/              - Destination folder for Learning dictionary, User dictionary,
    │  │                                and Frequency learning data
    │  │
    │  └linux/ ------------------------ Set of files for Linux
    │      └ConsoleSample/
    │          ├Makefile              - Makefile
    │          ├dic/                  - Dictionary folder
    │          │                        # Place dictionary files in this folder.
    │          │
    │          ├conf/                 - Dictionary loading configuration file for each language
    │          └rewrite/              - Destination folder for Learning dictionary, User dictionary,
    │                                    and Frequency learning data
    │
    └tool/ ----------------------------- Tool set
        └dtoa/
            ├conf                      - Configuration file for dictionary creation
            └dtoa.exe                  - Customized dictionary creation tool


6. Changeable constant number

    On src\include\nj_lib.h, the changeable constants are included.
    Change them according to the environment of the actual machine.

    NJ_UINT32, NJ_INT32, NJ_UINT16, NJ_INT16, NJ_UINT8, NJ_UINT8, NJ_CHAR
      Change the typedef definition depending on the data type.

    NJ_MAX_DIC                          Maximum number of dictionaries that can be mounted
    NJ_MAX_ADDITIONAL_INFO              Maximum number of the additional information
    NJ_MAX_LEN                          Maximum length of reading string to be converted
    NJ_MAX_RESULT_LEN                   Maximum length of the conversion candidates
    NJ_MAX_ADDITIONAL_LEN               Maximum length of the learnable additional information
    NJ_MAX_USER_LEN                     Maximum length of reading string for User Dictionary registration
    NJ_MAX_USER_KOUHO_LEN               Maximum length of candidate string for User Dictionary registration
    NJ_MAX_USER_ADDITIONAL_LEN          Maximum length of the additional information of the user dictionary word
    NJ_MAX_USER_COUNT                   Maximum number of registered words in the User Dictionary
    NJ_MAX_CANDIDATE                    Maximum number of obtained candidates
    NJ_MAX_FZK_LEN                      Maximum length of ancillary word analysis string in all candidate acquisition
    NJ_MAX_GET_RESULTS                  Maximum part of speech analysis number of same-reading (Yomi) candidates
    MM_MAX_MORPHO_LEN                   Maximum length of the morphological analysis string
    NJ_MAX_CHARSET                      Maximum number of registering Flexible character set
    NJ_SEARCH_CACHE_SIZE                Maximum cache area length
    NJ_CACHE_VIEW_CNT                   Maximum number of flexible candidate's display switching item
    NJ_CORRECT_WORK_SIZE                Input correction analysis work area size
    NJ_MAX_RENBUN_CANDIDATE             Maximum number of Multi-segment conversion candidates
    NJC_MAX_WORK_PHRASE                 Maximum number of conversion segments for work
    NJ_CAT_PRIORITY_RESERVED_DAILY_BIT  Number of reserved bits in the daily life expression category


7. Compilation

    Compile source code and include files in the [src] directory along with the application source code.

    Compile Option:
    NJ_ADD_STATE_TYPE2                Automatic updating of status setting bias values (NJ_STATE).

    NJ_OPT_EN_STATE                   Multilingual (English) status setting

    NJ_OPT_ZHCN_STATE                 Multilingual (Simplified Chinese) status setting

    NJ_OPT_ES_STATE                   Multilingual (Spanish) status setting

    NJ_OPT_DIC_STORAGE                Storage dictionary function

    NJ_CONVERT_KATA_TO_HIRA_VU_KATA   Output character type option (for Morphological analysis)

    NJ_CONVERT_KATA_TO_HIRA_VU_HIRA   Output character type option (for Morphological analysis)

-------------------------------------------------------------------------------
