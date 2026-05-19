#/***********************************************************
#  (C) OMRON DIGITAL CO., Ltd. 2017-2026 All Rights Reserved
# ***********************************************************/

SAMPLE = ConsoleSample
RM = rm -f
CC = gcc --include=../../../src_wfc/include/wfc_option.h

ENCODE =
ENGINE_OPT = -D WFC_DEMO
PMT =

CFLAGS = -O -Wall -m32 $(ENGINE_OPT) $(ENCODE) $(PMT)

SRC_IWNN = ../../../src
SRC_IWNN_EXTENSION_FILTER = $(SRC_IWNN)/extension/filter
SRC_IWNN_EXTENSION_GIJI = $(SRC_IWNN)/extension/giji

SRC_WFC = ../../../src_wfc

INCLUDE_IWNN = $(SRC_IWNN)/include
INCLUDE_IWNN_EXTENSION_FILTER = $(SRC_IWNN_EXTENSION_FILTER)
INCLUDE_IWNN_EXTENSION_GIJI = $(SRC_IWNN_EXTENSION_GIJI)

INCLUDE_WFC = $(SRC_WFC)/include

HEADERS = $(INCLUDE_IWNN)/nj_dic.h \
          $(INCLUDE_IWNN)/nj_dicif.h \
          $(INCLUDE_IWNN)/nj_err.h \
          $(INCLUDE_IWNN)/nj_ext.h \
          $(INCLUDE_IWNN)/nj_fio.h \
          $(INCLUDE_IWNN)/nj_lib.h \
          $(INCLUDE_IWNN)/njc.h \
          $(INCLUDE_IWNN)/njd.h \
          $(INCLUDE_IWNN)/nje.h \
          $(INCLUDE_IWNN)/njfilter.h \
          $(INCLUDE_IWNN)/njx_lib.h \
          $(INCLUDE_IWNN)/njx_state.h \
          $(INCLUDE_IWNN_EXTENSION_FILTER)/ex_filter.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_aipgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_aiptabU.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_cmpdg.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_fzkgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_giji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_gtabU.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_hrlgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmcgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmfgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmgtabU.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmgtabU_ZH.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmscgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_nmscgiji_ZH.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_pcpgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_predg.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_rmngiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_smpgiji.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_ctrlconvg.h \
          $(INCLUDE_IWNN_EXTENSION_GIJI)/ex_fepgiji.h \
          $(INCLUDE_WFC)/wfc_common.h \
          $(INCLUDE_WFC)/wfc_lib.h \
          $(INCLUDE_WFC)/wfc_option.h \
          ./njtable_cn.h

OBJ = mmapi.o \
      ncapi.o \
      ncconv.o \
      ndapi.o \
      ndbdic.o \
      ndcommon.o \
      ndcorr.o \
      ndfdic.o \
      ndldic.o \
      ndpdic.o \
      ndrdic.o \
      ndsdic.o \
      ndtdic.o \
      neapi.o \
      necode.o \
      nehomo.o \
      nfapi.o \
      nj_fio.o \
      nj_str.o \
      nj_regexp.o \
      ex_filter.o \
      ex_aipgiji.o \
      ex_cmpdg.o \
      ex_fzkgiji.o \
      ex_giji.o \
      ex_hrlgiji.o \
      ex_nmcgiji.o \
      ex_nmfgiji.o \
      ex_nmscgiji.o \
      ex_nmscgiji_ZH.o \
      ex_pcpgiji.o \
      ex_predg.o \
      ex_rmngiji.o \
      ex_smpgiji.o \
      ex_ctrlconvg.o \
      ex_fepgiji.o \
      wfc_common.o \
      wfc_conv.o \
      wfc_dic.o \
      wfc_morpho.o \
      wfc_search.o \
      wfc_string.o \
      wfc_sys.o \
      main.o


#----------------------------------------------------------
all : $(OBJ)
	$(CC) $(CFLAGS) -o $(SAMPLE) $(OBJ)

#----------------------------------------------------------
mmapi.o	: $(SRC_IWNN)/engine/mmapi.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/mmapi.c -I $(INCLUDE_IWNN)

ncapi.o	: $(SRC_IWNN)/engine/ncapi.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ncapi.c -I $(INCLUDE_IWNN)

ncconv.o	: $(SRC_IWNN)/engine/ncconv.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ncconv.c -I $(INCLUDE_IWNN)

ndapi.o	: $(SRC_IWNN)/engine/ndapi.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndapi.c -I $(INCLUDE_IWNN)

ndbdic.o	: $(SRC_IWNN)/engine/ndbdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndbdic.c -I $(INCLUDE_IWNN)

ndcommon.o	: $(SRC_IWNN)/engine/ndcommon.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndcommon.c -I $(INCLUDE_IWNN)

ndcorr.o	: $(SRC_IWNN)/engine/ndcorr.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndcorr.c -I $(INCLUDE_IWNN)

ndfdic.o	: $(SRC_IWNN)/engine/ndfdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndfdic.c -I $(INCLUDE_IWNN)

ndldic.o	: $(SRC_IWNN)/engine/ndldic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndldic.c -I $(INCLUDE_IWNN)

ndpdic.o	: $(SRC_IWNN)/engine/ndpdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndpdic.c -I $(INCLUDE_IWNN)

ndrdic.o	: $(SRC_IWNN)/engine/ndrdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndrdic.c -I $(INCLUDE_IWNN)

ndsdic.o	: $(SRC_IWNN)/engine/ndsdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndsdic.c -I $(INCLUDE_IWNN)

ndtdic.o	: $(SRC_IWNN)/engine/ndtdic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/ndtdic.c -I $(INCLUDE_IWNN)

neapi.o 	: $(SRC_IWNN)/engine/neapi.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/neapi.c -I $(INCLUDE_IWNN)

necode.o	: $(SRC_IWNN)/engine/necode.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/necode.c -I $(INCLUDE_IWNN)

nehomo.o	: $(SRC_IWNN)/engine/nehomo.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/nehomo.c -I $(INCLUDE_IWNN)

nfapi.o 	: $(SRC_IWNN)/engine/nfapi.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/nfapi.c -I $(INCLUDE_IWNN)

nj_fio.o 	: $(SRC_IWNN)/engine/nj_fio.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/nj_fio.c -I $(INCLUDE_IWNN)

nj_str.o	: $(SRC_IWNN)/engine/nj_str.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/nj_str.c -I $(INCLUDE_IWNN)

nj_regexp.o	: $(SRC_IWNN)/engine/nj_regexp.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN)/engine/nj_regexp.c -I $(INCLUDE_IWNN)

ex_filter.o	: $(SRC_IWNN_EXTENSION_FILTER)/ex_filter.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_FILTER)/ex_filter.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_FILTER)

ex_aipgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_aipgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_aipgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_cmpdg.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_cmpdg.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_cmpdg.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_fzkgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_fzkgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_fzkgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_giji.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_giji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_giji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_hrlgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_hrlgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_hrlgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_nmcgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_nmcgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_nmcgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_nmfgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_nmfgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_nmfgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_nmscgiji.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_nmscgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_nmscgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_nmscgiji_ZH.o : $(SRC_IWNN_EXTENSION_GIJI)/ex_nmscgiji_ZH.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_nmscgiji_ZH.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_pcpgiji.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_pcpgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_pcpgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_predg.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_predg.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_predg.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_rmngiji.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_rmngiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_rmngiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_smpgiji.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_smpgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_smpgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_ctrlconvg.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_ctrlconvg.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_ctrlconvg.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI)

ex_fepgiji.o	: $(SRC_IWNN_EXTENSION_GIJI)/ex_fepgiji.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_IWNN_EXTENSION_GIJI)/ex_fepgiji.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(SRC_IWNN_EXTENSION_FILTER)

wfc_common.o	: $(SRC_WFC)/engine/wfc_common.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_common.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC) -I ./

wfc_conv.o	: $(SRC_WFC)/engine/wfc_conv.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_conv.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

wfc_dic.o	: $(SRC_WFC)/engine/wfc_dic.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_dic.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

wfc_morpho.o	: $(SRC_WFC)/engine/wfc_morpho.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_morpho.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

wfc_search.o	: $(SRC_WFC)/engine/wfc_search.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_search.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

wfc_string.o	: $(SRC_WFC)/engine/wfc_string.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_string.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

wfc_sys.o	: $(SRC_WFC)/engine/wfc_sys.c $(HEADERS)
	$(CC) -c $(CFLAGS) $(SRC_WFC)/engine/wfc_sys.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_WFC)

main.o	: main.c $(HEADERS)
	$(CC) -c $(CFLAGS) main.c -I $(INCLUDE_IWNN) -I $(INCLUDE_IWNN_EXTENSION_GIJI) -I $(INCLUDE_IWNN_EXTENSION_FILTER) -I $(INCLUDE_WFC)


#----------------------------------------------------------

clean::
	$(RM) $(SAMPLE) *.o core $(SAMPLE).core $(SAMPLE).exe
