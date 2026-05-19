// @file IWnnLanguage_BN.cpp
//

#include "stdafx.h"

#include <richedit.h>
#include "wfc_lib.h"
#include "wfc_common.h"
#include "IWnnSample.h"
#include "IWnnSampleDlg.h"
#include "FontSet.h"
#include "IWnnSampleToggleMgr.h"
#include "IWnnLanguage_BN.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

BOOL CIWnnLanguage_BN::m_ToggleSetting = TRUE;
char CIWnnLanguage_BN::m_szFont[] = DEF_FONT_BN;

#define LIGATULE_TABLE_LEN    5
static CString ligatureTable[LIGATULE_TABLE_LEN][2] = {
    {_T("\u8001"), _T("\u09CD\u09B0")},
    {_T("\u8002"), _T("\u09B0\u09CD")},
    {_T("\u8003"), _T("\u099C\u09CD\u099E")},
    {_T("\u8004"), _T("\u0995\u09CD\u09B7")},
    {_T("\u8005"), _T("\u09AF\u09BC")},
};

#define QWERTY_INPUT_TABLE_LEN    547
static CString qwertyInputTable[QWERTY_INPUT_TABLE_LEN][2] = {
    {_T("\u09AFu"), _T("\u09AF\u09C1")},
    {_T("\u09AF\u09B0\u09B0i"), _T("\u09AF\u09C3")},
    {_T("\u09AF\u0985u"), _T("\u09AF\u09CC")},
    {_T("\u09AFi"), _T("\u09AF\u09BF")},
    {_T("\u09AFe"), _T("\u09AF\u09C7")},
    {_T("\u09AFE"), _T("\u09AF\u09C7")},
    {_T("\u09AFa"), _T("\u09AF\u09BE")},
    {_T("\u09AFA"), _T("\u09AF\u09BE")},
    {_T("\u09AFU"), _T("\u09AF\u09C2")},
    {_T("\u09AF\u09CBI"), _T("\u09AF\u09C8")},
    {_T("\u09AFO"), _T("\u09AF\u09CB")},
    {_T("\u09AFI"), _T("\u09AF\u09C0")},
    {_T("z"), _T("\u09AF")},
    {_T("Z"), _T("\u09AF")},
    {_T("\u09AF\u09BCu"), _T("\u09AF\u09BC\u09C1")},
    {_T("\u09AF\u09BC\u09B0\u09B0i"), _T("\u09AF\u09BC\u09C3")},
    {_T("\u09AF\u09BC\u0985u"), _T("\u09AF\u09BC\u09CC")},
    {_T("\u09AF\u09BCi"), _T("\u09AF\u09BC\u09BF")},
    {_T("\u09AF\u09BCe"), _T("\u09AF\u09BC\u09C7")},
    {_T("\u09AF\u09BCE"), _T("\u09AF\u09BC\u09C7")},
    {_T("\u09AF\u09BCa"), _T("\u09AF\u09BC\u09BE")},
    {_T("\u09AF\u09BCA"), _T("\u09AF\u09BC\u09BE")},
    {_T("\u09AF\u09BCU"), _T("\u09AF\u09BC\u09C2")},
    {_T("\u09AF\u09BC\u09CBI"), _T("\u09AF\u09BC\u09C8")},
    {_T("\u09AF\u09BCO"), _T("\u09AF\u09BC\u09CB")},
    {_T("\u09AF\u09BCI"), _T("\u09AF\u09BC\u09C0")},
    {_T("y"), _T("\u09AF\u09BC")},
    {_T("\u09ADu"), _T("\u09AD\u09C1")},
    {_T("\u09AD\u09B0\u09B0i"), _T("\u09AD\u09C3")},
    {_T("\u09AD\u0985u"), _T("\u09AD\u09CC")},
    {_T("\u09ADi"), _T("\u09AD\u09BF")},
    {_T("\u09ADe"), _T("\u09AD\u09C7")},
    {_T("\u09ADE"), _T("\u09AD\u09C7")},
    {_T("\u09ADa"), _T("\u09AD\u09BE")},
    {_T("\u09ADA"), _T("\u09AD\u09BE")},
    {_T("\u09ADU"), _T("\u09AD\u09C2")},
    {_T("\u09AD\u09CBI"), _T("\u09AD\u09C8")},
    {_T("\u09ADO"), _T("\u09AD\u09CB")},
    {_T("\u09ADI"), _T("\u09AD\u09C0")},
    {_T("v"), _T("\u09AD")},
    {_T("V"), _T("\u09AD")},
    {_T("u"), _T("\u0989")},
    {_T("\u09A4u"), _T("\u09A4\u09C1")},
    {_T("\u09A4\u09B0\u09B0i"), _T("\u09A4\u09C3")},
    {_T("\u09A4\u0985u"), _T("\u09A4\u09CC")},
    {_T("\u09A4i"), _T("\u09A4\u09BF")},
    {_T("\u09A5u"), _T("\u09A5\u09C1")},
    {_T("\u09A5\u09B0\u09B0i"), _T("\u09A5\u09C3")},
    {_T("\u09A5\u0985u"), _T("\u09A5\u09CC")},
    {_T("\u09A5i"), _T("\u09A5\u09BF")},
    {_T("\u09A5e"), _T("\u09A5\u09C7")},
    {_T("\u09A5E"), _T("\u09A5\u09C7")},
    {_T("\u09A5a"), _T("\u09A5\u09BE")},
    {_T("\u09A5A"), _T("\u09A5\u09BE")},
    {_T("\u09A5U"), _T("\u09A5\u09C2")},
    {_T("\u09A5\u09CBI"), _T("\u09A5\u09C8")},
    {_T("\u09A5O"), _T("\u09A5\u09CB")},
    {_T("\u09A5I"), _T("\u09A5\u09C0")},
    {_T("\u09A4h"), _T("\u09A5")},
    {_T("\u09A4H"), _T("\u09A5")},
    {_T("\u09A4e"), _T("\u09A4\u09C7")},
    {_T("\u09A4E"), _T("\u09A4\u09C7")},
    {_T("\u09A4a"), _T("\u09A4\u09BE")},
    {_T("\u09A4A"), _T("\u09A4\u09BE")},
    {_T("\u09A4U"), _T("\u09A4\u09C2")},
    {_T("\u09A4\u09CBI"), _T("\u09A4\u09C8")},
    {_T("\u09A4O"), _T("\u09A4\u09CB")},
    {_T("\u09A4I"), _T("\u09A4\u09C0")},
    {_T("t"), _T("\u09A4")},
    {_T("\u09B8u"), _T("\u09B8\u09C1")},
    {_T("\u09B8\u09B0\u09B0i"), _T("\u09B8\u09C3")},
    {_T("\u09B8\u0985u"), _T("\u09B8\u09CC")},
    {_T("\u09B8i"), _T("\u09B8\u09BF")},
    {_T("\u09B8\u09B9u"), _T("\u09B6\u09C1")},
    {_T("\u09B8\u09B9\u09B0\u09B0i"), _T("\u09B6\u09C3")},
    {_T("\u09B8\u09B9\u0985u"), _T("\u09B6\u09CC")},
    {_T("\u09B8\u09B9i"), _T("\u09B6\u09BF")},
    {_T("\u09B8\u09B9e"), _T("\u09B6\u09C7")},
    {_T("\u09B8\u09B9E"), _T("\u09B6\u09C7")},
    {_T("\u09B8\u09B9a"), _T("\u09B6\u09BE")},
    {_T("\u09B8\u09B9A"), _T("\u09B6\u09BE")},
    {_T("\u09B8\u09B9U"), _T("\u09B6\u09C2")},
    {_T("\u09B6\u09CBI"), _T("\u09B6\u09C8")},
    {_T("\u09B8\u09B9O"), _T("\u09B6\u09CB")},
    {_T("\u09B8\u09B9I"), _T("\u09B6\u09C0")},
    {_T("\u09B8h"), _T("\u09B6")},
    {_T("\u09B8H"), _T("\u09B6")},
    {_T("\u09B8e"), _T("\u09B8\u09C7")},
    {_T("\u09B8E"), _T("\u09B8\u09C7")},
    {_T("\u09B8a"), _T("\u09B8\u09BE")},
    {_T("\u09B8A"), _T("\u09B8\u09BE")},
    {_T("\u09B8U"), _T("\u09B8\u09C2")},
    {_T("\u09B8\u09CBI"), _T("\u09B8\u09C8")},
    {_T("\u09B8O"), _T("\u09B8\u09CB")},
    {_T("\u09B8I"), _T("\u09B8\u09C0")},
    {_T("s"), _T("\u09B8")},
    {_T("\u09B0u"), _T("\u09B0\u09C1")},
    {_T("\u09B0\u09B0\u09B0i"), _T("\u09B0\u09C3")},
    {_T("\u09B0\u09B0i"), _T("\u098B")},
    {_T("\u09B0\u0985u"), _T("\u09B0\u09CC")},
    {_T("\u09B0i"), _T("\u09B0\u09BF")},
    {_T("\u09B0e"), _T("\u09B0\u09C7")},
    {_T("\u09B0E"), _T("\u09B0\u09C7")},
    {_T("\u09B0a"), _T("\u09B0\u09BE")},
    {_T("\u09B0A"), _T("\u09B0\u09BE")},
    {_T("\u09B0U"), _T("\u09B0\u09C2")},
    {_T("\u09B0\u09CBI"), _T("\u09B0\u09C8")},
    {_T("\u09B0O"), _T("\u09B0\u09CB")},
    {_T("\u09B0I"), _T("\u09B0\u09C0")},
    {_T("r"), _T("\u09B0")},
    {_T("\u09AAu"), _T("\u09AA\u09C1")},
    {_T("\u09AA\u09B0\u09B0i"), _T("\u09AA\u09C3")},
    {_T("\u09AA\u0985u"), _T("\u09AA\u09CC")},
    {_T("\u09AAi"), _T("\u09AA\u09BF")},
    {_T("\u09AA\u09B9u"), _T("\u09AB\u09C1")},
    {_T("\u09AA\u09B9\u09B0\u09B0i"), _T("\u09AB\u09C3")},
    {_T("\u09AA\u09B9\u0985u"), _T("\u09AB\u09CC")},
    {_T("\u09AA\u09B9i"), _T("\u09AB\u09BF")},
    {_T("\u09AA\u09B9e"), _T("\u09AB\u09C7")},
    {_T("\u09AA\u09B9E"), _T("\u09AB\u09C7")},
    {_T("\u09AA\u09B9a"), _T("\u09AB\u09BE")},
    {_T("\u09AA\u09B9A"), _T("\u09AB\u09BE")},
    {_T("\u09AA\u09B9U"), _T("\u09AB\u09C2")},
    {_T("\u09AB\u09CBI"), _T("\u09AB\u09C8")},
    {_T("\u09AA\u09B9O"), _T("\u09AB\u09CB")},
    {_T("\u09AA\u09B9I"), _T("\u09AB\u09C0")},
    {_T("\u09AAh"), _T("\u09AB")},
    {_T("\u09AAH"), _T("\u09AB")},
    {_T("\u09AAe"), _T("\u09AA\u09C7")},
    {_T("\u09AAE"), _T("\u09AA\u09C7")},
    {_T("\u09AAa"), _T("\u09AA\u09BE")},
    {_T("\u09AAA"), _T("\u09AA\u09BE")},
    {_T("\u09AAU"), _T("\u09AA\u09C2")},
    {_T("\u09AA\u09CBI"), _T("\u09AA\u09C8")},
    {_T("\u09AAO"), _T("\u09AA\u09CB")},
    {_T("\u09AAI"), _T("\u09AA\u09C0")},
    {_T("p"), _T("\u09AA")},
    {_T("P"), _T("\u09AA")},
    {_T("o"), _T("\u0985")},
    {_T("\u09A8u"), _T("\u09A8\u09C1")},
    {_T("\u09A8\u09B0\u09B0i"), _T("\u09A8\u09C3")},
    {_T("\u09A8\u0985u"), _T("\u09A8\u09CC")},
    {_T("\u09A8i"), _T("\u09A8\u09BF")},
    {_T("\u09A8g"), _T("\u0982")},
    {_T("\u09A8G"), _T("\u0982")},
    {_T("\u09A8e"), _T("\u09A8\u09C7")},
    {_T("\u09A8E"), _T("\u09A8\u09C7")},
    {_T("\u09A8a"), _T("\u09A8\u09BE")},
    {_T("\u09A8A"), _T("\u09A8\u09BE")},
    {_T("\u09A8U"), _T("\u09A8\u09C2")},
    {_T("\u09A8\u09CBI"), _T("\u09A8\u09C8")},
    {_T("\u09A8O"), _T("\u09A8\u09CB")},
    {_T("\u09A8I"), _T("\u09A8\u09C0")},
    {_T("n"), _T("\u09A8")},
    {_T("\u09AEu"), _T("\u09AE\u09C1")},
    {_T("\u09AE\u09B0\u09B0i"), _T("\u09AE\u09C3")},
    {_T("\u09AE\u0985u"), _T("\u09AE\u09CC")},
    {_T("\u09AEi"), _T("\u09AE\u09BF")},
    {_T("\u09AEe"), _T("\u09AE\u09C7")},
    {_T("\u09AEE"), _T("\u09AE\u09C7")},
    {_T("\u09AEa"), _T("\u09AE\u09BE")},
    {_T("\u09AEA"), _T("\u09AE\u09BE")},
    {_T("\u09AEU"), _T("\u09AE\u09C2")},
    {_T("\u09AE\u09CBI"), _T("\u09AE\u09C8")},
    {_T("\u09AEO"), _T("\u09AE\u09CB")},
    {_T("\u09AEI"), _T("\u09AE\u09C0")},
    {_T("m"), _T("\u09AE")},
    {_T("M"), _T("\u09AE")},
    {_T("\u09B2u"), _T("\u09B2\u09C1")},
    {_T("\u09B2\u09B0\u09B0i"), _T("\u09B2\u09C3")},
    {_T("\u09B2\u0985u"), _T("\u09B2\u09CC")},
    {_T("\u09B2i"), _T("\u09B2\u09BF")},
    {_T("\u09B2e"), _T("\u09B2\u09C7")},
    {_T("\u09B2E"), _T("\u09B2\u09C7")},
    {_T("\u09B2a"), _T("\u09B2\u09BE")},
    {_T("\u09B2A"), _T("\u09B2\u09BE")},
    {_T("\u09B2U"), _T("\u09B2\u09C2")},
    {_T("\u09B2\u09CBI"), _T("\u09B2\u09C8")},
    {_T("\u09B2O"), _T("\u09B2\u09CB")},
    {_T("\u09B2I"), _T("\u09B2\u09C0")},
    {_T("l"), _T("\u09B2")},
    {_T("L"), _T("\u09B2")},
    {_T("\u0995u"), _T("\u0995\u09C1")},
    {_T("\u0995\u09B0\u09B0i"), _T("\u0995\u09C3")},
    {_T("\u0995\u0985u"), _T("\u0995\u09CC")},
    {_T("\u0995i"), _T("\u0995\u09BF")},
    {_T("\u0996u"), _T("\u0996\u09C1")},
    {_T("\u0996\u09B0\u09B0i"), _T("\u0996\u09C3")},
    {_T("\u0996\u0985u"), _T("\u0996\u09CC")},
    {_T("\u0996i"), _T("\u0996\u09BF")},
    {_T("\u0996e"), _T("\u0996\u09C7")},
    {_T("\u0996E"), _T("\u0996\u09C7")},
    {_T("\u0996a"), _T("\u0996\u09BE")},
    {_T("\u0996A"), _T("\u0996\u09BE")},
    {_T("\u0996U"), _T("\u0996\u09C2")},
    {_T("\u0996\u09CBI"), _T("\u0996\u09C8")},
    {_T("\u0996O"), _T("\u0996\u09CB")},
    {_T("\u0996I"), _T("\u0996\u09C0")},
    {_T("\u0995h"), _T("\u0996")},
    {_T("\u0995H"), _T("\u0996")},
    {_T("\u0995e"), _T("\u0995\u09C7")},
    {_T("\u0995E"), _T("\u0995\u09C7")},
    {_T("\u0995a"), _T("\u0995\u09BE")},
    {_T("\u0995A"), _T("\u0995\u09BE")},
    {_T("\u0995U"), _T("\u0995\u09C2")},
    {_T("\u0995\u09CBI"), _T("\u0995\u09C8")},
    {_T("\u0995O"), _T("\u0995\u09CB")},
    {_T("\u0995I"), _T("\u0995\u09C0")},
    {_T("k"), _T("\u0995")},
    {_T("K"), _T("\u0995")},
    {_T("\u099Cu"), _T("\u099C\u09C1")},
    {_T("\u099C\u09B0\u09B0i"), _T("\u099C\u09C3")},
    {_T("\u099C\u0985u"), _T("\u099C\u09CC")},
    {_T("\u099Ci"), _T("\u099C\u09BF")},
    {_T("\u099Du"), _T("\u099D\u09C1")},
    {_T("\u099D\u09B0\u09B0i"), _T("\u099D\u09C3")},
    {_T("\u099D\u0985u"), _T("\u099D\u09CC")},
    {_T("\u099Di"), _T("\u099D\u09BF")},
    {_T("\u099De"), _T("\u099D\u09C7")},
    {_T("\u099DE"), _T("\u099D\u09C7")},
    {_T("\u099Da"), _T("\u099D\u09BE")},
    {_T("\u099DA"), _T("\u099D\u09BE")},
    {_T("\u099DU"), _T("\u099D\u09C2")},
    {_T("\u099D\u09CBI"), _T("\u099D\u09C8")},
    {_T("\u099DO"), _T("\u099D\u09CB")},
    {_T("\u099DI"), _T("\u099D\u09C0")},
    {_T("\u099Ch"), _T("\u099D")},
    {_T("\u099CH"), _T("\u099D")},
    {_T("\u099Ce"), _T("\u099C\u09C7")},
    {_T("\u099CE"), _T("\u099C\u09C7")},
    {_T("\u099Ca"), _T("\u099C\u09BE")},
    {_T("\u099CA"), _T("\u099C\u09BE")},
    {_T("\u099CU"), _T("\u099C\u09C2")},
    {_T("\u099C\u09CBI"), _T("\u099C\u09C8")},
    {_T("\u099CO"), _T("\u099C\u09CB")},
    {_T("\u099CI"), _T("\u099C\u09C0")},
    {_T("j"), _T("\u099C")},
    {_T("J"), _T("\u099C")},
    {_T("i"), _T("\u0987")},
    {_T("\u09B9u"), _T("\u09B9\u09C1")},
    {_T("\u09B9\u09B0\u09B0i"), _T("\u09B9\u09C3")},
    {_T("\u09B9\u0985u"), _T("\u09B9\u09CC")},
    {_T("\u09B9i"), _T("\u09B9\u09BF")},
    {_T("\u09B9e"), _T("\u09B9\u09C7")},
    {_T("\u09B9E"), _T("\u09B9\u09C7")},
    {_T("\u09B9a"), _T("\u09B9\u09BE")},
    {_T("\u09B9A"), _T("\u09B9\u09BE")},
    {_T("\u09B9U"), _T("\u09B9\u09C2")},
    {_T("\u09B9\u09CBI"), _T("\u09B9\u09C8")},
    {_T("\u09B9O"), _T("\u09B9\u09CB")},
    {_T("\u09B9I"), _T("\u09B9\u09C0")},
    {_T("h"), _T("\u09B9")},
    {_T("H"), _T("\u09B9")},
    {_T("\u0997u"), _T("\u0997\u09C1")},
    {_T("\u0997\u09B0\u09B0i"), _T("\u0997\u09C3")},
    {_T("\u0997\u0985u"), _T("\u0997\u09CC")},
    {_T("\u0997i"), _T("\u0997\u09BF")},
    {_T("\u0998u"), _T("\u0998\u09C1")},
    {_T("\u0998\u09B0\u09B0i"), _T("\u0998\u09C3")},
    {_T("\u0998\u0985u"), _T("\u0998\u09CC")},
    {_T("\u0998i"), _T("\u0998\u09BF")},
    {_T("\u0998e"), _T("\u0998\u09C7")},
    {_T("\u0998E"), _T("\u0998\u09C7")},
    {_T("\u0998a"), _T("\u0998\u09BE")},
    {_T("\u0998A"), _T("\u0998\u09BE")},
    {_T("\u0998U"), _T("\u0998\u09C2")},
    {_T("\u0998\u09CBI"), _T("\u0998\u09C8")},
    {_T("\u0998O"), _T("\u0998\u09CB")},
    {_T("\u0998I"), _T("\u0998\u09C0")},
    {_T("\u0997h"), _T("\u0998")},
    {_T("\u0997H"), _T("\u0998")},
    {_T("\u0997e"), _T("\u0997\u09C7")},
    {_T("\u0997E"), _T("\u0997\u09C7")},
    {_T("\u0997a"), _T("\u0997\u09BE")},
    {_T("\u0997A"), _T("\u0997\u09BE")},
    {_T("\u0997U"), _T("\u0997\u09C2")},
    {_T("\u0997\u09CBI"), _T("\u0997\u09C8")},
    {_T("\u0997O"), _T("\u0997\u09CB")},
    {_T("\u0997I"), _T("\u0997\u09C0")},
    {_T("g"), _T("\u0997")},
    {_T("G"), _T("\u0997")},
    {_T("\u09ABu"), _T("\u09AB\u09C1")},
    {_T("\u09AB\u09B0\u09B0i"), _T("\u09AB\u09C3")},
    {_T("\u09AB\u0985u"), _T("\u09AB\u09CC")},
    {_T("\u09ABi"), _T("\u09AB\u09BF")},
    {_T("\u09ABe"), _T("\u09AB\u09C7")},
    {_T("\u09ABE"), _T("\u09AB\u09C7")},
    {_T("\u09ABa"), _T("\u09AB\u09BE")},
    {_T("\u09ABA"), _T("\u09AB\u09BE")},
    {_T("\u09ABU"), _T("\u09AB\u09C2")},
    {_T("\u09AB\u09CBI"), _T("\u09AB\u09C8")},
    {_T("\u09ABO"), _T("\u09AB\u09CB")},
    {_T("\u09ABI"), _T("\u09AB\u09C0")},
    {_T("f"), _T("\u09AB")},
    {_T("F"), _T("\u09AB")},
    {_T("e"), _T("\u098F")},
    {_T("E"), _T("\u098F")},
    {_T("\u09A6u"), _T("\u09A6\u09C1")},
    {_T("\u09A6\u09B0\u09B0i"), _T("\u09A6\u09C3")},
    {_T("\u09A6\u0985u"), _T("\u09A6\u09CC")},
    {_T("\u09A6i"), _T("\u09A6\u09BF")},
    {_T("\u09A7u"), _T("\u09A7\u09C1")},
    {_T("\u09A7\u09B0\u09B0i"), _T("\u09A7\u09C3")},
    {_T("\u09A7\u0985u"), _T("\u09A7\u09CC")},
    {_T("\u09A7i"), _T("\u09A7\u09BF")},
    {_T("\u09A7e"), _T("\u09A7\u09C7")},
    {_T("\u09A7E"), _T("\u09A7\u09C7")},
    {_T("\u09A7a"), _T("\u09A7\u09BE")},
    {_T("\u09A7A"), _T("\u09A7\u09BE")},
    {_T("\u09A7U"), _T("\u09A7\u09C2")},
    {_T("\u09A7\u09CBI"), _T("\u09A7\u09C8")},
    {_T("\u09A7O"), _T("\u09A7\u09CB")},
    {_T("\u09A7I"), _T("\u09A7\u09C0")},
    {_T("\u09A6h"), _T("\u09A7")},
    {_T("\u09A6H"), _T("\u09A7")},
    {_T("\u09A6e"), _T("\u09A6\u09C7")},
    {_T("\u09A6E"), _T("\u09A6\u09C7")},
    {_T("\u09A6a"), _T("\u09A6\u09BE")},
    {_T("\u09A6A"), _T("\u09A6\u09BE")},
    {_T("\u09A6U"), _T("\u09A6\u09C2")},
    {_T("\u09A6\u09CBI"), _T("\u09A6\u09C8")},
    {_T("\u09A6O"), _T("\u09A6\u09CB")},
    {_T("\u09A6I"), _T("\u09A6\u09C0")},
    {_T("d"), _T("\u09A6")},
    {_T("\u099Au"), _T("\u099A\u09C1")},
    {_T("\u099A\u09B0\u09B0i"), _T("\u099A\u09C3")},
    {_T("\u099A\u0985u"), _T("\u099A\u09CC")},
    {_T("\u099Ai"), _T("\u099A\u09BF")},
    {_T("\u099A\u09B9u"), _T("\u099B\u09C1")},
    {_T("\u099A\u09B9\u09B0\u09B0i"), _T("\u099B\u09C3")},
    {_T("\u099A\u09B9\u0985u"), _T("\u099B\u09CC")},
    {_T("\u099A\u09B9i"), _T("\u099B\u09BF")},
    {_T("\u099A\u09B9e"), _T("\u099B\u09C7")},
    {_T("\u099A\u09B9E"), _T("\u099B\u09C7")},
    {_T("\u099A\u09B9a"), _T("\u099B\u09BE")},
    {_T("\u099A\u09B9A"), _T("\u099B\u09BE")},
    {_T("\u099A\u09B9U"), _T("\u099B\u09C2")},
    {_T("\u099B\u09CBI"), _T("\u099B\u09C8")},
    {_T("\u099A\u09B9O"), _T("\u099B\u09CB")},
    {_T("\u099A\u09B9I"), _T("\u099B\u09C0")},
    {_T("\u099Ah"), _T("\u099B")},
    {_T("\u099AH"), _T("\u099B")},
    {_T("\u099Ae"), _T("\u099A\u09C7")},
    {_T("\u099AE"), _T("\u099A\u09C7")},
    {_T("\u099Aa"), _T("\u099A\u09BE")},
    {_T("\u099AA"), _T("\u099A\u09BE")},
    {_T("\u099AU"), _T("\u099A\u09C2")},
    {_T("\u099A\u09CBI"), _T("\u099A\u09C8")},
    {_T("\u099AO"), _T("\u099A\u09CB")},
    {_T("\u099AI"), _T("\u099A\u09C0")},
    {_T("c"), _T("\u099A")},
    {_T("\u09ACu"), _T("\u09AC\u09C1")},
    {_T("\u09AC\u09B0\u09B0i"), _T("\u09AC\u09C3")},
    {_T("\u09AC\u0985u"), _T("\u09AC\u09CC")},
    {_T("\u09ACi"), _T("\u09AC\u09BF")},
    {_T("\u09AC\u09B9u"), _T("\u09AD\u09C1")},
    {_T("\u09AC\u09B9\u09B0\u09B0i"), _T("\u09AD\u09C3")},
    {_T("\u09AC\u09B9\u0985u"), _T("\u09AD\u09CC")},
    {_T("\u09AC\u09B9i"), _T("\u09AD\u09BF")},
    {_T("\u09AC\u09B9e"), _T("\u09AD\u09C7")},
    {_T("\u09AC\u09B9E"), _T("\u09AD\u09C7")},
    {_T("\u09AC\u09B9a"), _T("\u09AD\u09BE")},
    {_T("\u09AC\u09B9A"), _T("\u09AD\u09BE")},
    {_T("\u09AC\u09B9U"), _T("\u09AD\u09C2")},
    {_T("\u09AD\u09CBI"), _T("\u09AD\u09C8")},
    {_T("\u09AC\u09B9O"), _T("\u09AD\u09CB")},
    {_T("\u09AC\u09B9I"), _T("\u09AD\u09C0")},
    {_T("\u09ACh"), _T("\u09AD")},
    {_T("\u09ACH"), _T("\u09AD")},
    {_T("\u09ACe"), _T("\u09AC\u09C7")},
    {_T("\u09ACE"), _T("\u09AC\u09C7")},
    {_T("\u09ACa"), _T("\u09AC\u09BE")},
    {_T("\u09ACA"), _T("\u09AC\u09BE")},
    {_T("\u09ACU"), _T("\u09AC\u09C2")},
    {_T("\u09AC\u09CBI"), _T("\u09AC\u09C8")},
    {_T("\u09ACO"), _T("\u09AC\u09CB")},
    {_T("\u09ACI"), _T("\u09AC\u09C0")},
    {_T("b"), _T("\u09AC")},
    {_T("B"), _T("\u09AC")},
    {_T("a"), _T("\u0986")},
    {_T("A"), _T("\u0986")},
    {_T("\u099Eu"), _T("\u099E\u09C1")},
    {_T("\u099E\u09B0\u09B0i"), _T("\u099E\u09C3")},
    {_T("\u099E\u0985u"), _T("\u099E\u09CC")},
    {_T("\u099Ei"), _T("\u099E\u09BF")},
    {_T("\u099Ee"), _T("\u099E\u09C7")},
    {_T("\u099EE"), _T("\u099E\u09C7")},
    {_T("\u099Ea"), _T("\u099E\u09BE")},
    {_T("\u099EA"), _T("\u099E\u09BE")},
    {_T("\u099EU"), _T("\u099E\u09C2")},
    {_T("\u099E\u09CBI"), _T("\u099E\u09C8")},
    {_T("\u099EO"), _T("\u099E\u09CB")},
    {_T("\u099EI"), _T("\u099E\u09C0")},
    {_T("Y"), _T("\u099E")},
    {_T("U"), _T("\u098A")},
    {_T("\u099Fu"), _T("\u099F\u09C1")},
    {_T("\u099F\u09B0\u09B0i"), _T("\u099F\u09C3")},
    {_T("\u099F\u0985u"), _T("\u099F\u09CC")},
    {_T("\u099Fi"), _T("\u099F\u09BF")},
    {_T("\u09A0u"), _T("\u09A0\u09C1")},
    {_T("\u09A0\u09B0\u09B0i"), _T("\u09A0\u09C3")},
    {_T("\u09A0\u0985u"), _T("\u09A0\u09CC")},
    {_T("\u09A0i"), _T("\u09A0\u09BF")},
    {_T("\u09A0e"), _T("\u09A0\u09C7")},
    {_T("\u09A0E"), _T("\u09A0\u09C7")},
    {_T("\u09A0a"), _T("\u09A0\u09BE")},
    {_T("\u09A0A"), _T("\u09A0\u09BE")},
    {_T("\u09A0U"), _T("\u09A0\u09C2")},
    {_T("\u09A0\u09CBI"), _T("\u09A0\u09C8")},
    {_T("\u09A0O"), _T("\u09A0\u09CB")},
    {_T("\u09A0I"), _T("\u09A0\u09C0")},
    {_T("\u099Fh"), _T("\u09A0")},
    {_T("\u099FH"), _T("\u09A0")},
    {_T("\u099Fe"), _T("\u099F\u09C7")},
    {_T("\u099FE"), _T("\u099F\u09C7")},
    {_T("\u099Fa"), _T("\u099F\u09BE")},
    {_T("\u099FA"), _T("\u099F\u09BE")},
    {_T("\u099FU"), _T("\u099F\u09C2")},
    {_T("\u099F\u09CBI"), _T("\u099F\u09C8")},
    {_T("\u099FO"), _T("\u099F\u09CB")},
    {_T("\u099FI"), _T("\u099F\u09C0")},
    {_T("T"), _T("\u099F")},
    {_T("\u09B6u"), _T("\u09B6\u09C1")},
    {_T("\u09B6\u09B0\u09B0i"), _T("\u09B6\u09C3")},
    {_T("\u09B6\u0985u"), _T("\u09B6\u09CC")},
    {_T("\u09B6i"), _T("\u09B6\u09BF")},
    {_T("\u09B7u"), _T("\u09B7\u09C1")},
    {_T("\u09B7\u09B0\u09B0i"), _T("\u09B7\u09C3")},
    {_T("\u09B7\u0985u"), _T("\u09B7\u09CC")},
    {_T("\u09B7i"), _T("\u09B7\u09BF")},
    {_T("\u09B7e"), _T("\u09B7\u09C7")},
    {_T("\u09B7E"), _T("\u09B7\u09C7")},
    {_T("\u09B7a"), _T("\u09B7\u09BE")},
    {_T("\u09B7A"), _T("\u09B7\u09BE")},
    {_T("\u09B7U"), _T("\u09B7\u09C2")},
    {_T("\u09B7\u09CBI"), _T("\u09B7\u09C8")},
    {_T("\u09B7O"), _T("\u09B7\u09CB")},
    {_T("\u09B7I"), _T("\u09B7\u09C0")},
    {_T("\u09B6h"), _T("\u09B7")},
    {_T("\u09B6H"), _T("\u09B7")},
    {_T("\u09B6e"), _T("\u09B6\u09C7")},
    {_T("\u09B6E"), _T("\u09B6\u09C7")},
    {_T("\u09B6a"), _T("\u09B6\u09BE")},
    {_T("\u09B6A"), _T("\u09B6\u09BE")},
    {_T("\u09B6U"), _T("\u09B6\u09C2")},
    {_T("\u09B6\u09CBI"), _T("\u09B6\u09C8")},
    {_T("\u09B6O"), _T("\u09B6\u09CB")},
    {_T("\u09B6I"), _T("\u09B6\u09C0")},
    {_T("S"), _T("\u09B6")},
    {_T("\u09A1\u09BCu"), _T("\u09A1\u09BC\u09C1")},
    {_T("\u09A1\u09BC\u09B0\u09B0i"), _T("\u09A1\u09BC\u09C3")},
    {_T("\u09A1\u09BC\u0985u"), _T("\u09A1\u09BC\u09CC")},
    {_T("\u09A1\u09BCi"), _T("\u09A1\u09BC\u09BF")},
    {_T("\u09A2\u09BCu"), _T("\u09A2\u09BC\u09C1")},
    {_T("\u09A2\u09BC\u09B0\u09B0i"), _T("\u09A2\u09BC\u09C3")},
    {_T("\u09A2\u09BC\u0985u"), _T("\u09A2\u09BC\u09CC")},
    {_T("\u09A2\u09BCi"), _T("\u09A2\u09BC\u09BF")},
    {_T("\u09A2\u09BCe"), _T("\u09A2\u09BC\u09C7")},
    {_T("\u09A2\u09BCE"), _T("\u09A2\u09BC\u09C7")},
    {_T("\u09A2\u09BCa"), _T("\u09A2\u09BC\u09BE")},
    {_T("\u09A2\u09BCA"), _T("\u09A2\u09BC\u09BE")},
    {_T("\u09A2\u09BCU"), _T("\u09A2\u09BC\u09C2")},
    {_T("\u09A2\u09BC\u09CBI"), _T("\u09A2\u09BC\u09C8")},
    {_T("\u09A2\u09BCO"), _T("\u09A2\u09BC\u09CB")},
    {_T("\u09A2\u09BCI"), _T("\u09A2\u09BC\u09C0")},
    {_T("\u09A1\u09BCh"), _T("\u09A2\u09BC")},
    {_T("\u09A1\u09BCH"), _T("\u09A2\u09BC")},
    {_T("\u09A1\u09BCe"), _T("\u09A1\u09BC\u09C7")},
    {_T("\u09A1\u09BCE"), _T("\u09A1\u09BC\u09C7")},
    {_T("\u09A1\u09BCa"), _T("\u09A1\u09BC\u09BE")},
    {_T("\u09A1\u09BCA"), _T("\u09A1\u09BC\u09BE")},
    {_T("\u09A1\u09BCU"), _T("\u09A1\u09BC\u09C2")},
    {_T("\u09A1\u09BC\u09CBI"), _T("\u09A1\u09BC\u09C8")},
    {_T("\u09A1\u09BCO"), _T("\u09A1\u09BC\u09CB")},
    {_T("\u09A1\u09BCI"), _T("\u09A1\u09BC\u09C0")},
    {_T("R"), _T("\u09A1\u09BC")},
    {_T("\u0993U"), _T("\u0994")},
    {_T("\u0993I"), _T("\u0990")},
    {_T("O"), _T("\u0993")},
    {_T("\u09A3u"), _T("\u09A3\u09C1")},
    {_T("\u09A3\u09B0\u09B0i"), _T("\u09A3\u09C3")},
    {_T("\u09A3\u0985u"), _T("\u09A3\u09CC")},
    {_T("\u09A3i"), _T("\u09A3\u09BF")},
    {_T("\u0999u"), _T("\u0999\u09C1")},
    {_T("\u0999\u09B0\u09B0i"), _T("\u0999\u09C3")},
    {_T("\u0999\u0985u"), _T("\u0999\u09CC")},
    {_T("\u0999i"), _T("\u0999\u09BF")},
    {_T("\u0999e"), _T("\u0999\u09C7")},
    {_T("\u0999E"), _T("\u0999\u09C7")},
    {_T("\u0999a"), _T("\u0999\u09BE")},
    {_T("\u0999A"), _T("\u0999\u09BE")},
    {_T("\u0999U"), _T("\u0999\u09C2")},
    {_T("\u0999\u09CBI"), _T("\u0999\u09C8")},
    {_T("\u0999O"), _T("\u0999\u09CB")},
    {_T("\u0999I"), _T("\u0999\u09C0")},
    {_T("\u09A3g"), _T("\u0999")},
    {_T("\u09A3G"), _T("\u0999")},
    {_T("\u09A3e"), _T("\u09A3\u09C7")},
    {_T("\u09A3E"), _T("\u09A3\u09C7")},
    {_T("\u09A3a"), _T("\u09A3\u09BE")},
    {_T("\u09A3A"), _T("\u09A3\u09BE")},
    {_T("\u09A3U"), _T("\u09A3\u09C2")},
    {_T("\u09A3\u09CBI"), _T("\u09A3\u09C8")},
    {_T("\u09A3O"), _T("\u09A3\u09CB")},
    {_T("\u09A3I"), _T("\u09A3\u09C0")},
    {_T("N"), _T("\u09A3")},
    {_T("I"), _T("\u0988")},
    {_T("\u09A1u"), _T("\u09A1\u09C1")},
    {_T("\u09A1\u09B0\u09B0i"), _T("\u09A1\u09C3")},
    {_T("\u09A1\u0985u"), _T("\u09A1\u09CC")},
    {_T("\u09A1i"), _T("\u09A1\u09BF")},
    {_T("\u09A2u"), _T("\u09A2\u09C1")},
    {_T("\u09A2\u09B0\u09B0i"), _T("\u09A2\u09C3")},
    {_T("\u09A2\u0985u"), _T("\u09A2\u09CC")},
    {_T("\u09A2i"), _T("\u09A2\u09BF")},
    {_T("\u09A2e"), _T("\u09A2\u09C7")},
    {_T("\u09A2E"), _T("\u09A2\u09C7")},
    {_T("\u09A2a"), _T("\u09A2\u09BE")},
    {_T("\u09A2A"), _T("\u09A2\u09BE")},
    {_T("\u09A2U"), _T("\u09A2\u09C2")},
    {_T("\u09A2\u09CBI"), _T("\u09A2\u09C8")},
    {_T("\u09A2O"), _T("\u09A2\u09CB")},
    {_T("\u09A2I"), _T("\u09A2\u09C0")},
    {_T("\u09A1h"), _T("\u09A2")},
    {_T("\u09A1H"), _T("\u09A2")},
    {_T("\u09A1e"), _T("\u09A1\u09C7")},
    {_T("\u09A1E"), _T("\u09A1\u09C7")},
    {_T("\u09A1a"), _T("\u09A1\u09BE")},
    {_T("\u09A1A"), _T("\u09A1\u09BE")},
    {_T("\u09A1U"), _T("\u09A1\u09C2")},
    {_T("\u09A1\u09CBI"), _T("\u09A1\u09C8")},
    {_T("\u09A1O"), _T("\u09A1\u09CB")},
    {_T("\u09A1I"), _T("\u09A1\u09C0")},
    {_T("D"), _T("\u09A1")},
    {_T("\u099Bu"), _T("\u099B\u09C1")},
    {_T("\u099B\u09B0\u09B0i"), _T("\u099B\u09C3")},
    {_T("\u099B\u0985u"), _T("\u099B\u09CC")},
    {_T("\u099Bi"), _T("\u099B\u09BF")},
    {_T("\u099Be"), _T("\u099B\u09C7")},
    {_T("\u099BE"), _T("\u099B\u09C7")},
    {_T("\u099Ba"), _T("\u099B\u09BE")},
    {_T("\u099BA"), _T("\u099B\u09BE")},
    {_T("\u099BU"), _T("\u099B\u09C2")},
    {_T("\u099B\u09CBI"), _T("\u099B\u09C8")},
    {_T("\u099BO"), _T("\u099B\u09CB")},
    {_T("\u099BI"), _T("\u099B\u09C0")},
    {_T("C"), _T("\u099B")},
};

/**
 * @brief デフォルトコンストラクタ
 */
CIWnnLanguage_BN::CIWnnLanguage_BN() : CIWnnLanguage() {
}

/**
 * @brief ベンガル語 -inscript- フルキーボードコンストラクタ
 */
CIWnnLanguage_BN::CIWnnLanguage_BN(CDirector_inscript director) : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_BN_INSCRIPT_FULL;
    m_LangMode     = LANGID_BN;
    m_LangText     = _T("Bengali inscript Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,|||-+  ´@?|");
    m_KeyMap.SetAt(0, 0x09E7);
    m_KeyMap.SetAt(1, 0x09E8);
    m_KeyMap.SetAt(2, 0x09E9);
    m_KeyMap.SetAt(3, 0x09EA);
    m_KeyMap.SetAt(4, 0x09EB);
    m_KeyMap.SetAt(5, 0x09EC);
    m_KeyMap.SetAt(6, 0x09ED);
    m_KeyMap.SetAt(7, 0x09EE);
    m_KeyMap.SetAt(8, 0x09EF);
    m_KeyMap.SetAt(9, 0x09E6);

    m_KeyMap.SetAt(10, 0x09CC);
    m_KeyMap.SetAt(11, 0x09C8);
    m_KeyMap.SetAt(12, 0x09BE);
    m_KeyMap.SetAt(13, 0x09C0);
    m_KeyMap.SetAt(14, 0x09C2);
    m_KeyMap.SetAt(15, 0x09AC);
    m_KeyMap.SetAt(16, 0x09B9);
    m_KeyMap.SetAt(17, 0x0997);
    m_KeyMap.SetAt(18, 0x09A6);
    m_KeyMap.SetAt(19, 0x099C);

    m_KeyMap.SetAt(20, 0x09CB);
    m_KeyMap.SetAt(21, 0x09C7);
    m_KeyMap.SetAt(22, 0x09CD);
    m_KeyMap.SetAt(23, 0x09BF);
    m_KeyMap.SetAt(24, 0x09C1);
    m_KeyMap.SetAt(25, 0x09AA);
    m_KeyMap.SetAt(26, 0x09B0);
    m_KeyMap.SetAt(27, 0x0995);
    m_KeyMap.SetAt(28, 0x09A4);

    m_KeyMap.SetAt(31, 0x0982);
    m_KeyMap.SetAt(32, 0x09AE);
    m_KeyMap.SetAt(33, 0x09A8);
    m_KeyMap.SetAt(34, 0x09B2);
    m_KeyMap.SetAt(35, 0x09B8);
    m_KeyMap.SetAt(36, 0x099A);
    m_KeyMap.SetAt(37, 0x099F);
    m_KeyMap.SetAt(38, 0x09AF);
    m_KeyMap.SetAt(39, 0x09A1);

    m_KeyMap.SetAt(41, 0x200C);
    m_KeyMap.SetAt(42, 0x09F7);
    m_KeyMap.SetAt(43, 0x002C);
    m_KeyMap.SetAt(46, 0x002E);
    m_KeyMap.SetAt(47, 0x09BC);
    m_KeyMap.SetAt(48, 0x09C3);

    m_KeyMapA = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,|||-+  ´@?|");

    m_KeyMapA.SetAt(0, 0x09E7);
    m_KeyMapA.SetAt(1, 0x09E8);
    m_KeyMapA.SetAt(2, 0x09E9);
    m_KeyMapA.SetAt(3, 0x09EA);
    m_KeyMapA.SetAt(4, 0x09EB);
    m_KeyMapA.SetAt(5, 0x09EC);
    m_KeyMapA.SetAt(6, 0x09ED);
    m_KeyMapA.SetAt(7, 0x09EE);
    m_KeyMapA.SetAt(8, 0x09EF);
    m_KeyMapA.SetAt(9, 0x09E6);

    m_KeyMapA.SetAt(10, 0x09CC);
    m_KeyMapA.SetAt(11, 0x09C8);
    m_KeyMapA.SetAt(12, 0x09BE);
    m_KeyMapA.SetAt(13, 0x09C0);
    m_KeyMapA.SetAt(14, 0x09C2);
    m_KeyMapA.SetAt(15, 0x09AC);
    m_KeyMapA.SetAt(16, 0x09B9);
    m_KeyMapA.SetAt(17, 0x0997);
    m_KeyMapA.SetAt(18, 0x09A6);
    m_KeyMapA.SetAt(19, 0x099C);

    m_KeyMapA.SetAt(20, 0x09CB);
    m_KeyMapA.SetAt(21, 0x09C7);
    m_KeyMapA.SetAt(22, 0x09CD);
    m_KeyMapA.SetAt(23, 0x09BF);
    m_KeyMapA.SetAt(24, 0x09C1);
    m_KeyMapA.SetAt(25, 0x09AA);
    m_KeyMapA.SetAt(26, 0x09B0);
    m_KeyMapA.SetAt(27, 0x0995);
    m_KeyMapA.SetAt(28, 0x09A4);

    m_KeyMapA.SetAt(31, 0x0982);
    m_KeyMapA.SetAt(32, 0x09AE);
    m_KeyMapA.SetAt(33, 0x09A8);
    m_KeyMapA.SetAt(34, 0x09B2);
    m_KeyMapA.SetAt(35, 0x09B8);
    m_KeyMapA.SetAt(36, 0x099A);
    m_KeyMapA.SetAt(37, 0x099F);
    m_KeyMapA.SetAt(38, 0x09AF);
    m_KeyMapA.SetAt(39, 0x09A1);

    m_KeyMapA.SetAt(41, 0x200C);
    m_KeyMapA.SetAt(42, 0x09F7);
    m_KeyMapA.SetAt(43, 0x002C);
    m_KeyMapA.SetAt(46, 0x002E);
    m_KeyMapA.SetAt(47, 0x09BC);
    m_KeyMapA.SetAt(48, 0x09C3);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM;|||||  !?-|");

    m_KeyMapS.SetAt(0, 0x8001); /* 合字 U+09CD U+09B0 */
    m_KeyMapS.SetAt(1, 0x8002); /* 合字 U+09B0 U+09CD */
    m_KeyMapS.SetAt(2, 0x8003); /* 合字 U+099C U+09CD U+099E */
    m_KeyMapS.SetAt(3, 0x09A4);
    m_KeyMapS.SetAt(4, 0x8004); /* 合字 U+0995 U+09CD U+09B7 */
    m_KeyMapS.SetAt(5, 0x09B6);
    m_KeyMapS.SetAt(6, 0x0028);
    m_KeyMapS.SetAt(7, 0x0029);
    m_KeyMapS.SetAt(8, 0x0983);
    m_KeyMapS.SetAt(9, 0x098B);

    m_KeyMapS.SetAt(10, 0x0994);
    m_KeyMapS.SetAt(11, 0x0990);
    m_KeyMapS.SetAt(12, 0x0986);
    m_KeyMapS.SetAt(13, 0x0988);
    m_KeyMapS.SetAt(14, 0x098A);
    m_KeyMapS.SetAt(15, 0x09AD);
    m_KeyMapS.SetAt(16, 0x0999);
    m_KeyMapS.SetAt(17, 0x0998);
    m_KeyMapS.SetAt(18, 0x09A7);
    m_KeyMapS.SetAt(19, 0x099D);

    m_KeyMapS.SetAt(20, 0x0993);
    m_KeyMapS.SetAt(21, 0x098F);
    m_KeyMapS.SetAt(22, 0x0985);
    m_KeyMapS.SetAt(23, 0x0987);
    m_KeyMapS.SetAt(24, 0x0989);
    m_KeyMapS.SetAt(25, 0x09AB);
    m_KeyMapS.SetAt(26, 0x09A2);
    m_KeyMapS.SetAt(27, 0x0996);
    m_KeyMapS.SetAt(28, 0x09A5);

    m_KeyMapS.SetAt(31, 0x0981);
    m_KeyMapS.SetAt(32, 0x09A3);
    m_KeyMapS.SetAt(33, 0x099E);
    m_KeyMapS.SetAt(34, 0x099B);
    m_KeyMapS.SetAt(35, 0x09A0);
    m_KeyMapS.SetAt(36, 0x09B6);
    m_KeyMapS.SetAt(37, 0x09B7);
    m_KeyMapS.SetAt(38, 0x8005); /* 合字 U+09AF U+09BC */
    m_KeyMapS.SetAt(39, 0x09CE);

    m_KeyMapS.SetAt(41, 0x200C);
    m_KeyMapS.SetAt(43, 0x0027);
    m_KeyMapS.SetAt(46, 0x0021);
    m_KeyMapS.SetAt(47, 0x003F);
    m_KeyMapS.SetAt(48, 0x002D);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief ベンガル語 -qwerty- フルキーボードコンストラクタ
 */
CIWnnLanguage_BN::CIWnnLanguage_BN(CDirector_qwerty director) : CIWnnLanguage() {
    m_Lang         = LANG_TYPE_BN_QWERTY_FULL;
    m_LangMode     = LANGID_BN;
    m_LangText     = _T("Bengali qwerty Full Key");

    m_CandModeText = _T("Prediction");
    m_SoftKeyLT    = _T("Conversion");
    m_SoftKeyLB    = _T("");
    m_SoftKeyRT    = _T("");
    m_SoftKeyRB    = _T("");

    m_KeyMap = _T("1234567890qwertyuiopasdfghjkl||zxcvbnm,?||-+  ||'|");
    m_KeyMap.SetAt(0, 0x09E7);
    m_KeyMap.SetAt(1, 0x09E8);
    m_KeyMap.SetAt(2, 0x09E9);
    m_KeyMap.SetAt(3, 0x09EA);
    m_KeyMap.SetAt(4, 0x09EB);
    m_KeyMap.SetAt(5, 0x09EC);
    m_KeyMap.SetAt(6, 0x09ED);
    m_KeyMap.SetAt(7, 0x09EE);
    m_KeyMap.SetAt(8, 0x09EF);
    m_KeyMap.SetAt(9, 0x09E6);

    m_KeyMap.SetAt(41, 0x200C);
    m_KeyMap.SetAt(43, 0x09BC);
    m_KeyMap.SetAt(46, 0x09CD);
    m_KeyMap.SetAt(47, 0x09F7);

    m_KeyMapA = _T("1234567890qwertyuio|as||||||||||||||||,.||-+  @?'|");

    m_KeyMapA.SetAt(10, 0x0985);
    m_KeyMapA.SetAt(11, 0x0986);
    m_KeyMapA.SetAt(12, 0x0987);
    m_KeyMapA.SetAt(13, 0x0988);
    m_KeyMapA.SetAt(14, 0x0989);
    m_KeyMapA.SetAt(15, 0x098A);
    m_KeyMapA.SetAt(16, 0x098B);
    m_KeyMapA.SetAt(17, 0x098F);
    m_KeyMapA.SetAt(18, 0x0990);

    m_KeyMapA.SetAt(20, 0x0993);
    m_KeyMapA.SetAt(21, 0x0994);

    m_KeyMapA.SetAt(41, 0x200C);

    m_KeyMapS = _T("!\"#$%&/()=QWERTYUIOPASDFGHJKL||ZXCVBNM,.||_|  @|||");

    m_KeyMapS.SetAt(41, 0x200C);
    m_KeyMapS.SetAt(43, 0x0981);
    m_KeyMapS.SetAt(47, 0x09CE);
    m_KeyMapS.SetAt(48, 0x0983);

    m_DlgButtonIndex = -1;
    m_BytesPerLetter = 1;
    m_CandidateListLength = 30;

    LoadBitmap();
}

/**
 * @brief デストラクタ
 */
CIWnnLanguage_BN::~CIWnnLanguage_BN() {
}

/**
 * @brief 辞書ロード処理
 */
void CIWnnLanguage_BN::LoadDic(WFC_UINT8 *pWfcClass, CHARFORMAT &charFormat) {
    WFC_UINT8 filename[256];
    WFC_CLASS *wfc = NULL;

    /* WFC_CLASS型にキャスト */
    wfc = (WFC_CLASS*)pWfcClass;

    /* 辞書ロード */
    memset(filename, 0x0, sizeof(filename));
    wfc_sys_sprintf(filename, (const WFC_UINT8 *)"%s/%s.conf", IWNN_SAMPLE_CONF_DIR, IWNN_SAMPLE_LANG_DIC_BN);

    WFC_DIC_SET_OPTION dic_set_option;
    memset(&dic_set_option, 0x0, sizeof(dic_set_option));
    dic_set_option.autoconv_cnt   = NJ_MAX_CANDIDATE;
    dic_set_option.ext_mode       = NJ_OPT_FORECAST_TOP_FREQ;
    dic_set_option.capitalize_flg = WFC_CAPITALIZE_ON;

    wfc_load_dic_set(pWfcClass, filename, WFC_CONF_TYPE_FILE, m_Lang, &dic_set_option);

    /* 言語設定 指定 */
    wfc_set_active_dic_set(pWfcClass, m_Lang);

    BuildCharFormat(charFormat);
    m_RenewAllDisp = TRUE;
}

/**
 * @brief ビットマップリソース読み込み処理
 */
void CIWnnLanguage_BN::LoadBitmap() {
    if (m_Lang == LANG_TYPE_BN_INSCRIPT_FULL) {
        m_Bitmap.LoadBitmap(IDB_BMP_BNINSCRIPTFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_BNINSCRIPTFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_BNINSCRIPTFULL_S);
    } else {
        m_Bitmap.LoadBitmap(IDB_BMP_BNQWERTYFULL);
        m_BitmapA.LoadBitmap(IDB_BMP_BNQWERTYFULL_A);
        m_BitmapS.LoadBitmap(IDB_BMP_BNQWERTYFULL_S);
    }
}

/**
 * @brief 背景画像設定処理
 */
void CIWnnLanguage_BN::SetBitmap(BOOL isShift, BOOL isAlt, CStatic* pStBitmap) {
    if (isShift) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapS);
    } else if (isAlt) {
        pStBitmap->SetBitmap((HBITMAP)m_BitmapA);
    } else {
        pStBitmap->SetBitmap((HBITMAP)m_Bitmap);
    }
    m_RenewAllDisp = TRUE;
}

/**
 * @brief CHARFORMAT構築処理
 */
void CIWnnLanguage_BN::BuildCharFormat(CHARFORMAT& charFormat) {
    charFormat.cbSize   = sizeof(charFormat);
    charFormat.dwMask   = CFM_CHARSET | CFM_FACE | CFM_SIZE ;
    charFormat.bCharSet = ANSI_CHARSET;
    charFormat.yHeight  = 14 * 20;
    memset(charFormat.szFaceName, 0x00, sizeof(charFormat.szFaceName));
    MultiByteToWideChar(CP_OEMCP, MB_PRECOMPOSED, CIWnnLanguage_BN::m_szFont, (int)strlen(CIWnnLanguage_BN::m_szFont),
                        charFormat.szFaceName, (sizeof(charFormat.szFaceName) / sizeof(TCHAR)));
}

/**
 * @brief トグルON判定処理
 * @param CString   allString
 * @return BOOL
 */
BOOL CIWnnLanguage_BN::_IsToggleON() {
    BOOL bRet = FALSE;

    if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_ALLON) {
        bRet = TRUE;
    } else if (CIWnnSampleDlg::m_ToggleSetting == ToggleSetting_INDIVIDUAL) {
        bRet = m_ToggleSetting;
    }

    return bRet;
}

/**
 * @brief 文字キー入力処理
 * @param UINT       nFlags
 * @param CPoint     point
 * @param BOOL&      isShift
 * @param BOOL&      isAlt
 * @param int&       yomiIndex
 * @param CString&   fixedString
 * @param CString&   selectingString
 * @param CString&   convertedString
 * @param CString&   yomiFixedString
 * @param CString&   yomiUnspecifiedString
 * @param int&       selectingStringLength
 * @param int&       selectingYomiLength
 * @param int&       processMode
 * @return void
 */
WCHAR CIWnnLanguage_BN::_CharacterKey(WFC_UINT8* pWfcClass,
                                      CStatic*   pStBitmap,
                                      BOOL&      isShift,
                                      BOOL&      isAlt,
                                      int&       yomiIndex,
                                      CRichEditCtrl* pCandEdit,
                                      CString&   fixedString,
                                      CString&   selectingString,
                                      CString&   convertedString,
                                      CString&   yomiFixedString,
                                      CString&   yomiUnspecifiedString,
                                      int&       selectingStringLength,
                                      int&       selectingYomiLength,
                                      int&       processMode) {
    BOOL    preShift   = isShift;
    BOOL    preAlt     = isAlt;
    WCHAR   aLetter    = 0x0000;
    CString toggleChar = "";
    int     autoSpace  = 0;
    int     ret;

    if (m_IsCandidateSelecting) {
        // 候補選択中の文字入力
        // →確定、引き続き文字入力
        FixString(pWfcClass,
                  fixedString,
                  selectingString,
                  convertedString,
                  yomiFixedString,
                  yomiUnspecifiedString,
                  selectingYomiLength,
                  processMode);
        autoSpace++;
    }

    if (convertedString.IsEmpty() == TRUE) {
        /*
         * convertedStringが空の場合、
         * selectingStringの終端の1文字を取り出す
         */
        //toggleChar      = selectingString.Right(1);
        //convertedString = toggleChar;
        //selectingString.Delete(selectingString.GetLength() - 1);
        convertedString = selectingString;
        selectingString = "";
    }
    if (_IsToggleON() == FALSE) {
        /*
         * トグル設定がOFFの場合、トグル状態をリセット
         */
        ResetToggle();
    }

    CString* pKeyMapTable[] = {
        &m_KeyMap, &m_KeyMapS, &m_KeyMapA
    };

    aLetter = DoToggle(m_Lang,
                       m_DlgButtonIndex,
                       convertedString,
                       isShift,
                       isAlt,
                       pKeyMapTable);

    if (m_Lang == LANG_TYPE_BN_INSCRIPT_FULL) {
        for (int i = 0; i < LIGATULE_TABLE_LEN; i++) {
            ret = convertedString.Find(ligatureTable[i][0]);
            if (ret >= 0) {
                convertedString.Replace(ligatureTable[i][0], ligatureTable[i][1]);
                break;
            }
        }
    } else {
        int index = -1;
        int maxLen = -1;
        for (int i = 0; i < QWERTY_INPUT_TABLE_LEN; i++) {
            ret = convertedString.Find(qwertyInputTable[i][0]);
            if (ret >= 0) {
                if (maxLen < qwertyInputTable[i][0].GetLength()) {
                    index = i;
                    maxLen = qwertyInputTable[i][0].GetLength();
                }
            }
        }
        if (index >= 0) {
            convertedString.Replace(qwertyInputTable[index][0], qwertyInputTable[index][1]);
        }
    }

    if (aLetter != 0x0000) {
        if ((aLetter == 0x0020) &&
            (processMode == IWNNS_PROMODE_PREDICTION)) {
            /*
             * PREDICTIONモードで入力文字がスペースの場合
             */
            if (autoSpace > 0) {
                _TrimAutoSpace(fixedString); /* 候補リスト確定時に            */
                                             /*   自動挿入したスペースを削除  */
            }

            FixString(pWfcClass,
                      fixedString,
                      selectingString,
                      convertedString,
                      yomiFixedString,
                      yomiUnspecifiedString,
                      selectingYomiLength,
                      processMode);

            _TrimAutoSpace(fixedString);     /* 直前のFixString()で           */
                                             /*   自動挿入したスペースを削除  */
        } else {
            _ResetAutoSpace();
            if (toggleChar.IsEmpty() == FALSE) {
                selectingString += convertedString;
                convertedString  = "";
            }
        }
    } else {
        if (toggleChar.IsEmpty() == FALSE) {
            selectingString += convertedString;
            convertedString  = "";
        }
    }

    if ((IsOpeningSentence(fixedString,
                           selectingString,
                           convertedString,
                           yomiUnspecifiedString) == TRUE) &&
        (processMode == IWNNS_PROMODE_PREDICTION)) {
        isShift = FALSE;
        isAlt   = FALSE;
    } else if (_IsToggleON() == FALSE) {
        isShift = FALSE;
        isAlt   = FALSE;
    }

    if ((isShift != preShift) || (isAlt != preAlt)) {
        SetBitmap(isShift, isAlt, pStBitmap);
    }

    return aLetter;
}

/**
 * @brief Miscキー入力処理
 * @param UINT       nFlags
 * @param CPoint     point
 * @param BOOL&      isShift
 * @param BOOL&      isAlt
 * @param int&       yomiIndex
 * @param CString&   fixedString
 * @param CString&   selectingString
 * @param CString&   convertedString
 * @param CString&   yomiFixedString
 * @param CString&   yomiUnspecifiedString
 * @param int&       selectingStringLength
 * @param int&       selectingYomiLength
 * @param int&       processMode
 * @return void
 */
void CIWnnLanguage_BN::_MiscKey(WFC_UINT8* pWfcClass,
                                CStatic*   pStBitmap,
                                BOOL&      isShift,
                                BOOL&      isAlt,
                                int&       yomiIndex,
                                CRichEditCtrl* pCandEdit,
                                CString&   fixedString,
                                CString&   selectingString,
                                CString&   convertedString,
                                CString&   yomiFixedString,
                                CString&   yomiUnspecifiedString,
                                int&       selectingStringLength,
                                int&       selectingYomiLength,
                                int&       processMode) {
    WFC_CLASS *wfc = (WFC_CLASS*) pWfcClass;
    int buttonIndex = _GetMiscKey(m_DlgButtonIndex);
    CString allString;

    switch (buttonIndex) {
    case IWWNS_DLGBTN_CLR:
        if (m_YomiHunHunString.IsEmpty() == 0) {
            _HunHunInput(buttonIndex,
                         pWfcClass,
                         fixedString,
                         yomiFixedString,
                         selectingString,
                         convertedString,
                         selectingYomiLength,
                         yomiIndex,
                         processMode);
        } else {
            _ClearKey(pWfcClass,
                      fixedString,
                      selectingString,
                      convertedString,
                      yomiFixedString,
                      yomiUnspecifiedString,
                      selectingStringLength,
                      selectingYomiLength,
                      processMode);
        }
        break;

    case IWWNS_DLGBTN_ENTER:
        // フルキーボード: Enter
        if (selectingString.GetLength() <= 0) {
            // 選択文字列長が0以下の場合、改行する
            fixedString += "\n";
            break;
        }
    case IWWNS_DLGBTN_CENTER:
        // センターキー：確定
        FixString(pWfcClass,
                  fixedString,
                  selectingString,
                  convertedString,
                  yomiFixedString,
                  yomiUnspecifiedString,
                  selectingYomiLength,
                  processMode);
        if (fixedString.IsEmpty() != TRUE) {
            isShift = FALSE;
            isAlt   = FALSE;
            SetBitmap(isShift, isAlt, pStBitmap);
        }
        break;

    case IWWNS_DLGBTN_LEFT:
        if (m_IsCandidateListing) {
            if (processMode == IWNNS_PROMODE_CONVERSION) {
                _ExSelectingLength(FALSE,
                                   selectingYomiLength,
                                   yomiFixedString);
                GetCandidates(pWfcClass,
                              yomiFixedString,
                              selectingYomiLength,
                              selectingYomiLength,
                              selectingString,
                              convertedString,
                              0,
                              NJ_MAX_LEN,
                              processMode);
            } else if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_LEFT, selectingString, pCandEdit);
            } else {
                _HunHunInput(buttonIndex,
                             pWfcClass,
                             fixedString,
                             yomiFixedString,
                             selectingString,
                             convertedString,
                             selectingYomiLength,
                             yomiIndex,
                             processMode);
            }
        } else {
            _HunHunInput(buttonIndex,
                         pWfcClass,
                         fixedString,
                         yomiFixedString,
                         selectingString,
                         convertedString,
                         selectingYomiLength,
                         yomiIndex,
                         processMode);
        }
        break;

    case IWWNS_DLGBTN_RIGHT:
        if (m_IsCandidateSelecting) {
            // 候補選択モード→候補変更
            _SelectCandidate(CANDIR_RIGHT, selectingString, pCandEdit);
        } else if ((m_IsCandidateListing) &&
                   (processMode == IWNNS_PROMODE_CONVERSION)) {
            // 候補選択中かつ変換モード 文節伸縮
            _ExSelectingLength(TRUE,
                               selectingYomiLength,
                               yomiFixedString);
            GetCandidates(pWfcClass,
                          yomiFixedString,
                          selectingYomiLength,
                          selectingYomiLength,
                          selectingString,
                          convertedString,
                          0,
                          NJ_MAX_LEN,
                          processMode);
        } else {
            _HunHunInput(buttonIndex,
                         pWfcClass,
                         fixedString,
                         yomiFixedString,
                         selectingString,
                         convertedString,
                         selectingYomiLength,
                         yomiIndex,
                         processMode);
        }
        // トグルリセット
        ResetToggle();
        break;

    case IWWNS_DLGBTN_DOWN:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_DOWN, selectingString, pCandEdit);
            } else {
                // 候補選択モードへ
                struct CAND_LIST *cp;

                // 0 == m_CandidateListIndex
                cp = (struct CAND_LIST *)m_CandArray->GetAt(0);
                selectingString = cp->candidate;

                m_IsCandidateSelecting = TRUE;
                m_CandidateListIndex = 0;
                _HunHunReset();
            }
        } else {
            // 読みのみ入力；予測ないし変換モードへ
            // 候補一覧取得(→m_CandArrayに設定される)
            GetCandidates(pWfcClass,
                          yomiFixedString,
                          0,
                          selectingYomiLength,
                          selectingString,
                          convertedString,
                          0,
                          NJ_MAX_LEN,
                          processMode);
            if ((selectingString.GetLength() == 0) &&
                (convertedString.GetLength() == 0)) {
                fixedString += "\n";
            }
        }

        // トグルリセット
        ResetToggle();
        break;

    case IWWNS_DLGBTN_UP:
        if (m_IsCandidateListing) {
            if (m_IsCandidateSelecting) {
                _SelectCandidate(CANDIR_UP, selectingString, pCandEdit);
            } else {
                // 候補選択モードへ
                struct CAND_LIST *cp;

                m_IsCandidateSelecting = TRUE;
                // 最後の候補
                m_CandidateListIndex = (int)(m_CandArray->GetSize() - 1);

                cp = (struct CAND_LIST *)m_CandArray->GetAt(m_CandidateListIndex);
                selectingString = cp->candidate;
                _HunHunReset();
            } // else do nothing
        } else {
            // 予測ないし変換モードへ
            // 候補一覧取得(→m_CandArrayに設定される)
            GetCandidates(pWfcClass,
                          yomiFixedString,
                          0,
                          selectingYomiLength,
                          selectingString,
                          convertedString,
                          0,
                          NJ_MAX_LEN,
                          processMode);
        }
        break;

    case IWWNS_DLGBTN_MAIL:
    case IWWNS_DLGBTN_SOFT_L1:
        if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_PREDICTION) {
            /* 予測モード → 変換モードへ遷移 */
            processMode            = IWNNS_PROMODE_CONVERSION;
            m_IsCandidateSelecting = FALSE;
            m_CandidateListIndex   = 0;
            m_RenewModeDisp        = TRUE;
            m_YomiHunHunString.Empty();
        } else if ((processMode & ~IWNNS_PROMODE_EISUKANA) == IWNNS_PROMODE_CONVERSION) {
            /* 変換モード → 予測モードへ遷移 */
            processMode            = IWNNS_PROMODE_PREDICTION;
            m_RenewModeDisp        = TRUE;

        } else {
            /* 英数カナモードでは、無効キー扱い */
            break;
        }
        // ボタンの描画は後で

        // 全読みで候補取得
        GetCandidates(pWfcClass,
                      yomiFixedString,
                      0,
                      selectingYomiLength,
                      selectingString,
                      convertedString,
                      0,
                      NJ_MAX_LEN,
                      processMode);
        break;

    case IWWNS_DLGBTN_MENU:
    case IWWNS_DLGBTN_SOFT_L2:
        if (m_IsCandidateSelecting) {
            DeleteWord(pWfcClass,
                       yomiFixedString,
                       0,
                       selectingYomiLength,
                       selectingString,
                       convertedString,
                       0,
                       NJ_MAX_LEN,
                       processMode);
        }
        break;

    case IWWNS_DLGBTN_ANY:
    case IWWNS_DLGBTN_SOFT_R1:
        GetCandidates(pWfcClass,
                      yomiFixedString,
                      0,
                      selectingYomiLength,
                      selectingString,
                      convertedString,
                      0,
                      NJ_MAX_LEN,
                      processMode);
        break;

    case IWWNS_DLGBTN_SET:
    case IWWNS_DLGBTN_SOFT_R2:
        break;

    default:
        // 無視
        break;
    }
}
