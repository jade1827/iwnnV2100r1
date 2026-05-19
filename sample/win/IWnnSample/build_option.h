/******************************************************
  (C) OMRON DIGITAL CO., Ltd. 2010-2025 All Rights Reserved
 ******************************************************/

/***********************************************************/
/** 
 *  @file   build_option.h
 *  
 *  @brief  共通ビルドオプション
 *
 */
/***********************************************************/
#ifndef _BUILD_OPTION_H_
#define _BUILD_OPTION_H_

//#define IWNN_SAMPLE_ENV_VC2005

#ifdef IWNN_SAMPLE_ENV_VC2005
#define _CRT_SECURE_NO_WARNINGS
#define WINVER                  0x0501  // WindowsXP
#endif /* IWNN_SAMPLE_ENV_VC2005 */

#endif /* _BUILD_OPTION_H_ */
