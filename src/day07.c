#include "days.h"
#include <assert.h>
#include <ctype.h>
#include <dynamic_array.h>
#include <parsing.h>
#include <point.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_ID_LEN 7

typedef enum {
  NODE_TYPE_UNKNOWN,
  NODE_TYPE_POINT,
  NODE_TYPE_OFFSET,
  NODE_TYPE_BETWEEN,
} node_type_t;

typedef struct node_t {
  char id[MAX_ID_LEN];
  node_type_t type;
  union {
    point_t point;
    struct {
      point_t offset;
      struct node_t *ref;
    } offset;
    struct {
      struct node_t *ref_a;
      struct node_t *ref_b;
    } between;
  };
} node_t;

DEFARR(node_t);

typedef struct {
  char id[MAX_ID_LEN];
  point_t p;
} known_point_t;
DEFARR(known_point_t);

known_point_t_array_t known_points;

static void parse_id(const char **input, char *bfr) {
  int id_idx = 0;
  while (isupper((*input)[id_idx])) {
    bfr[id_idx] = (*input)[id_idx];
    id_idx++;
  }
  *input += id_idx;
}

static void print_node(node_t n) {
  switch (n.type) {
  case NODE_TYPE_POINT:
    printf("[P] %s is at %d,%d\n", n.id, n.point.x, n.point.y);
    break;
  case NODE_TYPE_OFFSET:
    printf("[O] %s %d,%d from %s\n", n.id, n.offset.offset.x, n.offset.offset.y,
           n.offset.ref ? n.offset.ref->id : "NULL");
    break;
  case NODE_TYPE_BETWEEN:
    printf("[B] %s is between %s and %s\n", n.id,
           n.between.ref_a ? n.between.ref_a->id : "NULL",
           n.between.ref_b ? n.between.ref_b->id : "NULL");
    break;
  case NODE_TYPE_UNKNOWN:
    printf("[U] %s is UNKNOWN\n", n.id);
  }
}

static node_t *parse_index_for_id(const char **input, node_t_array_t nodes) {
  size_t input_id_len = 0;
  while (isupper((*input)[input_id_len]))
    input_id_len++;

  for (int i = 0; i < nodes.len; i++) {
    char *node_id = nodes.elts[i].id;
    size_t node_id_len = strlen(node_id);
    size_t len = node_id_len > input_id_len ? node_id_len : input_id_len;
    if (strncmp(node_id, *input, len) == 0) {
      *input += len;
      return &nodes.elts[i];
    }
  }
  *input += input_id_len;
  return 0;
}

static int find_index_for_id(const char *id, node_t_array_t nodes) {
  for (int i = 0; i < nodes.len; i++) {
    if (strcmp(id, nodes.elts[i].id) == 0) {
      return i;
    }
  }
  assert(false && "index for id");
}

static node_t_array_t parse(const char *input) {
  node_t_array_t nodes = {0};
  const char *input_original = input;

  while (*input) {
    assert(isupper(*input));
    node_t n = {0};
    known_point_t kp = {.id = {0}, .p = (point_t){.x = -1, .y = -1}};

    n.type = NODE_TYPE_UNKNOWN;
    parse_id(&input, n.id);
    memcpy(kp.id, n.id, MAX_ID_LEN);
    bool seen = false;
    for (int i = 0; i < known_points.len; i++) {
      if (strncmp(known_points.elts[i].id, n.id, MAX_ID_LEN) == 0) {
        seen = true;
        break;
      }
    }
    if (!seen) {
      DA_APPEND(nodes, n);
    }

    while (*input && !isupper(*input))
      input++;
  }

  // for (int i = 0; i < nodes.len; i++) {
  //   print_node(nodes.elts[i]);
  // }
  // printf("\n");

  input = input_original;
  while (*input) {
    node_t node = {0};
    parse_id(&input, node.id);
    input += strlen(" is ");
    if (*input == 'a') { // is at x,y
      node.type = NODE_TYPE_POINT;
      input += strlen("at ");
      node.point.x = parse_int(&input);
      assert(*(input++) == ',');
      node.point.y = parse_int(&input);
    } else if (*input == 'b') { // is between a and b
      node.type = NODE_TYPE_BETWEEN;
      input += strlen("between ");
      node.between.ref_a = parse_index_for_id(&input, nodes);
      input += strlen(" and ");
      node.between.ref_b = parse_index_for_id(&input, nodes);
    } else { // is x,y from a
      node.type = NODE_TYPE_OFFSET;
      node.offset.offset.x = parse_int(&input);
      assert(*(input++) == ',');
      node.offset.offset.y = parse_int(&input);
      input += strlen(" from ");
      node.offset.ref = parse_index_for_id(&input, nodes);
    }
    nodes.elts[find_index_for_id(node.id, nodes)] = node;
    assert(*(input++) == '\n');
  }
  return nodes;
}

#define IS_NULL_POINT(p) ((p).x == -1 && (p).y == -1)
static point_t find_point(node_t *node) {
  assert(node);
  switch (node->type) {
  case NODE_TYPE_POINT:
    break;
  case NODE_TYPE_OFFSET:
    point_t ref_point = find_point(node->offset.ref);
    if (IS_NULL_POINT(ref_point))
      return ref_point;
    node->type = NODE_TYPE_POINT;
    node->point = point_add(node->offset.offset, ref_point);
    break;
  case NODE_TYPE_BETWEEN:
    point_t ref_a_point = find_point(node->between.ref_a);
    if (IS_NULL_POINT(ref_a_point))
      return ref_a_point;
    point_t ref_b_point = find_point(node->between.ref_b);
    if (IS_NULL_POINT(ref_b_point))
      return ref_b_point;
    node->type = NODE_TYPE_POINT;
    node->point = (point_t){
        .x = (ref_a_point.x + ref_b_point.x) / 2,
        .y = (ref_a_point.y + ref_b_point.y) / 2,
    };
    break;
  case NODE_TYPE_UNKNOWN:
    // printf("UNKNOWN POINT: ");
    // print_node(*node);
    return (point_t){.x = -1, .y = -1};
  }
  return node->point;
}

static int part1(node_t_array_t nodes) {
  node_t *shovel;
  for (int i = 0; i < nodes.len; i++) {
    if (strncmp("SHOVEL", nodes.elts[i].id, 6) == 0) {
      shovel = &nodes.elts[i];
    }
  }

  point_t shov_p = find_point(shovel);
  printf("shov_p: (%d,%d)\n", shov_p.x, shov_p.y);
  return 0;
}

static int part2(node_t_array_t nodes) {
  node_t *shovel;
  for (int i = 0; i < nodes.len; i++) {
    if (strncmp("BH", nodes.elts[i].id, MAX_ID_LEN) == 0) {
      shovel = &nodes.elts[i];
    }
  }

  point_t shov_p = find_point(shovel);
  printf("shov_p: (%d,%d)\n", shov_p.x, shov_p.y);
  return 0;
}

result_t day07(const char *input) {
  node_t_array_t nodes = parse(input);

  for (int i = 0; i < nodes.len; i++) {
    node_t *n = &nodes.elts[i];
    point_t p = find_point(n);
    if (p.x == -1 && p.y == -1) {
      continue;
    }
  }

  for (int i = 0; i < nodes.len; i++) {
    print_node(nodes.elts[i]);
  }
  int r1 = part1(nodes);

  // for (int i = 0; i < nodes.len; i++) {
  //   print_node(nodes.elts[i]);
  // }

  int r2 = part2(nodes);

  return (result_t){
      .part1 = r1,
      .part2 = r2,
  };
}

/*
[O] PT 250,33 from TKCSVP
[U] TKCSVP is UNKNOWN
[B] PRS is between JBRHK and JBKV
[U] JBRHK is UNKNOWN
[B] JBKV is between WCRHGF and PNMPDM
[O] CPNKB -290,29 from TSN
[U] TSN is UNKNOWN
[O] RVVQHQ 134,-179 from TJ
[U] TJ is UNKNOWN
[P] MMDMN is at 15489,11581
[P] F is at 15363,11988
[P] KQCPS is at 15535,12106
[B] JFRG is between PB and TCN
[U] DPTKQS is UNKNOWN
[U] STH is UNKNOWN
[O] VMCH -41,-306 from HST
[U] FPTVBR is UNKNOWN
[B] RKD is between BGSPH and RSHPD
[U] BGSPH is UNKNOWN
[O] RSHPD 137,-39 from PCDWK
[O] TD 159,-49 from QDK
[U] PPJMG is UNKNOWN
[B] FVPWH is between WQ and KD
[O] WKHHK 235,-19 from GTP
[U] GTP is UNKNOWN
[O] CKM 62,270 from QKFMDG
[U] QKFMDG is UNKNOWN
[P] CKFQ is at 14447,13048
[B] RJH is between CRMHWK and DNFM
[B] CRMHWK is between VJH and VCBS
[U] DNFM is UNKNOWN
[B] QHHJ is between GHPN and WGCP
[O] BN 0,120 from VS
[U] HTK is UNKNOWN
[O] PBRWRP 4,-120 from QTT
[O] TBQFWM -137,39 from BGSPH
[O] QFFGN -60,31 from NBDK
[U] RHB is UNKNOWN
[P] NPPW is at 14420,12086
[B] KTN is between TJPN and GNTDVR
[U] TJPN is UNKNOWN
[O] GNTDVR -206,149 from WHMH
[B] JVS is between VFNH and FPKJWD
[U] VFNH is UNKNOWN
[U] FPKJWD is UNKNOWN
[P] DS is at 12709,14363
[B] QKVBC is between NVFHB and BDH
[U] MCG is UNKNOWN
[U] BDH is UNKNOWN
[O] NNGQ -100,134 from DNQB
[P] QKVBSJ is at 12549,15196
[B] JV is between MWM and TFP
[O] RW 98,41 from FF
[U] TFP is UNKNOWN
[B] MRJJD is between CMV and KJMN
[U] CMV is UNKNOWN
[U] KJMN is UNKNOWN
[U] GHPN is UNKNOWN
[U] WGCP is UNKNOWN
[O] JGTH -112,-71 from MFCKPG
[O] MN -268,90 from SGW
[B] SGW is between SCMM and NB
[B] RGKQV is between RMCSF and GDJT
[U] RMCSF is UNKNOWN
[O] GDJT -194,12 from MDN
[P] HWWWDQ is at 12731,13813
[P] PVFFVW is at 13154,14707
[U] MGRBDB is UNKNOWN
[P] BJHRQ is at 13101,15137
[P] RCB is at 13152,15233
[O] CCNV 122,-98 from RVVQHQ
[B] CVQVTT is between KPFVS and SPT
[U] KPFVS is UNKNOWN
[B] SPT is between JSF and P
[P] CKMQFV is at 12519,14527
[P] MW is at 12483,14417
[U] WQNNF is UNKNOWN
[B] NJCV is between PV and DQVMW
[U] PV is UNKNOWN
[B] WH is between BMF and PS
[O] CKJN 140,-54 from VS
[U] VS is UNKNOWN
[P] DH is at 14057,12928
[O] DNMBWJ -59,271 from PHRPRD
[U] PHRPRD is UNKNOWN
[P] TV is at 14799,12330
[P] GDB is at 14775,12189
[O] KFNHR -94,-239 from NBBTGV
[U] NBBTGV is UNKNOWN
[P] RK is at 14084,12961
[O] WMHB -67,-89 from PQQ
[U] GHVCD is UNKNOWN
[O] HRJS 136,74 from JBJ
[U] VVQBGJ is UNKNOWN
[P] WDFT is at 13038,15116
[U] SBB is UNKNOWN
[U] VD is UNKNOWN
[B] CPMHN is between DK and CDN
[P] DK is at 12867,14884
[U] CDN is UNKNOWN
[B] KWKCQ is between RMMH and KPPN
[U] RMMH is UNKNOWN
[U] KPPN is UNKNOWN
[B] KSJK is between WC and CHRW
[P] RQNGM is at 13221,14476
[B] DQPMQB is between SB and JG
[U] WDDSDK is UNKNOWN
[U] SB is UNKNOWN
[O] DC -290,29 from TSN
[O] GGMJQ 80,75 from VWR
[U] VWR is UNKNOWN
[O] FJBH 404,377 from DW
[U] DW is UNKNOWN
[P] HJTV is at 14572,13173
[P] FTF is at 13293,14789
[O] MF -236,-34 from GGRMM
[U] GGRMM is UNKNOWN
[O] WDGVJ -104,-18 from PFGD
[U] PFGD is UNKNOWN
[B] BH is between CFBNGG and QDFJQ
[U] X is UNKNOWN
[U] QDFJQ is UNKNOWN
[P] FFS is at 15358,11809
[P] RKVB is at 15338,11690
[O] WCRHGF 105,-44 from JKDD
[U] PNMPDM is UNKNOWN
[O] JCPDJQ 155,147 from RMBMVP
[U] RMBMVP is UNKNOWN
[P] NWBT is at 14529,12536
[B] TPG is between QHVG and QGBMT
[U] DHGCV is UNKNOWN
[B] BJRG is between DQVMW and SKBK
[U] SKBK is UNKNOWN
[B] TMGCKN is between BFHSN and DWWTRN
[B] RPJVQ is between DBQDHW and GRBBW
[U] RDS is UNKNOWN
[P] DFV is at 14406,12439
[P] TMNHKJ is at 14371,12456
[P] TR is at 14441,12422
[P] NH is at 14482,12138
[B] MRPD is between QTRNKK and HTNR
[U] QTRNKK is UNKNOWN
[P] HTNR is at 13726,15207
[P] NCPCP is at 13850,16097
[O] FGPMV -108,229 from HQSHR
[P] KFHCHC is at 12511,15333
[B] HNDM is between NHNNC and VM
[P] PNWD is at 14358,12557
[P] DBHD is at 15500,12473
[P] HJJH is at 14041,12160
[P] NM is at 13936,12275
[P] WQH is at 14146,12045
[O] CPT -223,6 from FPTVBR
[O] FKST -136,172 from VQNV
[U] VQNV is UNKNOWN
[O] CD 114,112 from GGMJQ
[O] ST -60,-95 from NG
[U] GRBPR is UNKNOWN
[P] WWFK is at 12865,15578
[O] QKCKW -4,120 from HTK
[U] QTT is UNKNOWN
[B] PWRBD is between NCDJQN and GM
[P] SDKKPV is at 13244,15176
[U] GM is UNKNOWN
[B] HBJSDM is between JNDRNP and MKF
[O] JD 16,94 from GBJJN
[U] JNDRNP is UNKNOWN
[B] NRNDHK is between NSQ and TQWG
[B] NSQ is between FBWDPH and SFBBHT
[B] TQWG is between KM and MNH
[P] KQRQ is at 13508,15252
[O] RVDFHW 101,-112 from DJ
[O] NTJGQ 266,34 from DBQDHW
[U] DBQDHW is UNKNOWN
[B] FHF is between DBM and WQM
[P] DBM is at 13044,15378
[U] WQM is UNKNOWN
[B] FSWDVP is between TFDCPK and WTWG
[B] TFDCPK is between DSQGG and HWV
[B] WTWG is between JS and RV
[B] BCWST is between MN and KQVNJ
[B] KQVNJ is between VDCD and RHB
[O] FTJD -68,60 from CHVBWK
[P] RVWPFJ is at 13497,15625
[U] FFVJCS is UNKNOWN
[U] PBJJT is UNKNOWN
[P] KDH is at 15360,11511
[P] HFSD is at 14247,11982
[B] NCQCFR is between CWR and BHDF
[B] CWR is between TFSJN and SMJQQC
[B] BHDF is between SGKTM and DS
[O] MFCKPG 64,139 from JTCP
[U] JTCP is UNKNOWN
[P] WMGJT is at 12660,15159
[U] SFP is UNKNOWN
[U] DDV is UNKNOWN
[O] PKGDDB -38,61 from HQSHR
[O] FC 117,-87 from SHJJ
[O] PH 49,6 from RS
[O] RS 236,284 from KVSK
[P] KBNDVD is at 14348,13203
[O] CGBSD 219,139 from SCDPQM
[U] SCDPQM is UNKNOWN
[O] DQVMW -112,129 from JHKQVT
[U] JHKQVT is UNKNOWN
[O] DQR -125,268 from FBWDPH
[U] FBWDPH is UNKNOWN
[B] WTRQ is between QPS and TCSRW
[B] SHJJ is between NQQ and NV
[P] HQMCK is at 14467,12469
[P] NMDN is at 14391,12586
[O] WPNM -15,-421 from PG
[U] PW is UNKNOWN
[P] JC is at 14781,11709
[B] QJRR is between MCQKTR and GRQQP
[P] MCQKTR is at 13239,15103
[O] GRQQP 43,77 from GH
[B] SR is between KJMN and CMV
[B] SBWKP is between WG and WPNRBM
[U] WG is UNKNOWN
[O] WPNRBM 134,-88 from QPS
[P] JKH is at 13491,15735
[P] SWCQFW is at 12878,15342
[P] QD is at 12924,15223
[P] TNBB is at 12832,15461
[P] FRMB is at 13552,15791
[P] CNC is at 12903,15154
[B] TF is between FDNKS and VBWFKS
[U] PCDWK is UNKNOWN
[P] VFR is at 15499,11102
[B] SBN is between FWHWCT and QSB
[P] HC is at 12893,15837
[P] GKFH is at 14471,12138
[B] GSP is between HTSCQ and BM
[U] HTSCQ is UNKNOWN
[U] BM is UNKNOWN
[B] CS is between HDMJ and MBP
[U] HDMJ is UNKNOWN
[B] MBP is between FQ and DMMJWH
[P] BCH is at 13283,16197
[P] CJBBPM is at 13176,16397
[O] GSFJ 61,9 from BPMD
[B] BPMD is between HTPV and PT
[O] JTSV 100,-115 from PS
[O] MSJBVF 115,-192 from SG
[P] JGDF is at 13994,13012
[P] C is at 13904,13063
[B] KCVB is between PSR and HN
[U] PSR is UNKNOWN
[B] KMV is between QTBTGK and DSVDS
[B] JKHJKD is between WVNWJB and STKC
[O] WVNWJB -80,-63 from FQDFWP
[B] STKC is between HVS and RQMTQ
[P] PCKWH is at 14902,12482
[P] TK is at 14832,12676
[B] MSKJ is between DBPDP and DWKPGM
[B] FTRKKK is between PBJJT and FFVJCS
[U] DBPDP is UNKNOWN
[P] JQ is at 14806,13074
[P] MQMG is at 14700,12817
[P] MPDHW is at 14650,13118
[P] GJMD is at 14689,12281
[P] GCPJK is at 14766,12137
[P] BNSQJ is at 14612,12425
[O] BC 43,77 from GH
[P] TBRB is at 14533,12109
[P] SCDM is at 14772,12303
[U] QTBTGK is UNKNOWN
[O] DSVDS -52,-13 from DNFM
[P] FRG is at 14986,12541
[P] HKBMJ is at 14794,12371
[B] WPJJ is between WTTJC and VPTG
[U] WTTJC is UNKNOWN
[U] WWVRTQ is UNKNOWN
[B] FPNFRJ is between PM and PBV
[U] HST is UNKNOWN
[O] QBWNSF 66,-11 from NRQ
[B] RQCSCG is between VN and FB
[U] VN is UNKNOWN
[B] FB is between VQK and BWMDW
[O] CDSBCJ 66,-13 from DPVK
[B] THT is between MDVKDT and PRD
[O] BQB -298,-305 from TQSKV
[O] MFQ 142,24 from THKC
[B] PSPBQQ is between BFBBWR and RDSDR
[U] BFBBWR is UNKNOWN
[O] QJ 220,137 from SWRSRH
[O] SWRSRH 45,-215 from MKF
[O] JSF -277,65 from MJ
[U] P is UNKNOWN
[U] DSTT is UNKNOWN
[B] RP is between QWM and PDVN
[U] PDVN is UNKNOWN
[U] DWKPGM is UNKNOWN
[U] FQDFWP is UNKNOWN
[B] DMW is between WQM and QBJMW
[O] JBFSNH -191,155 from TMTDQM
[U] BDTFR is UNKNOWN
[P] GGV is at 13699,15313
[U] JQPS is UNKNOWN
[O] TVGM 181,41 from HGCFH
[O] TSJJV 1,151 from DJVR
[B] VDCD is between WWSJ and MWQG
[U] WWSJ is UNKNOWN
[B] MWQG is between MHVBF and MVM
[P] SN is at 14657,12102
[P] CDTMTT is at 14534,12174
[P] S is at 14780,12030
[B] QCV is between NRD and CVQVTT
[U] PDM is UNKNOWN
[U] NRD is UNKNOWN
[P] TTTDTH is at 14559,12293
[P] DRKSTS is at 14587,12381
[P] JNKKC is at 14531,12205
[O] FRPTWW 452,9 from HN
[P] FCNP is at 13048,15296
[O] CTVBW -154,187 from FSJQH
[B] NS is between TMTDQM and SPKN
[U] TMTDQM is UNKNOWN
[O] SPKN 191,-155 from BDTFR
[O] WQR 194,-12 from RMCSF
[U] HVS is UNKNOWN
[U] RQMTQ is UNKNOWN
[B] RRDD is between SBB and CTK
[P] CTK is at 12997,15528
[O] QV 11,219 from TDWB
[B] TP is between HGCTFG and BBDN
[B] MTSH is between MKGMB and BTTPCS
[O] CBQHJ -223,-182 from PKWWR
[U] WQ is UNKNOWN
[B] KD is between WPNRBM and GVW
[P] JJ is at 14560,12575
[O] WBPQW 253,-42 from RHTJMS
[U] KSRD is UNKNOWN
[B] QVBBQS is between VBWFKS and FDNKS
[B] PNWTG is between BTTPCS and MKGMB
[B] NKGVCN is between VDRBJ and GSDJS
[O] NKG 382,-45 from SMJTDR
[O] TVCD -66,72 from BVK
[U] VBCQV is UNKNOWN
[P] BB is at 14148,11895
[B] BWDRSW is between MMFMTN and CDWRQK
[B] SSNVQ is between FN and FKCMHS
[U] KVSK is UNKNOWN
[O] FMDMGD 37,164 from RJH
[B] DTJDK is between KH and WBRFWS
[B] KH is between HT and QF
[B] WBRFWS is between VFNH and FPKJWD
[B] TJV is between WQNNF and JFM
[U] JFM is UNKNOWN
[U] SGKTM is UNKNOWN
[B] HDQJ is between JSBMVK and NSQ
[B] JSBMVK is between GSP and RMMH
[O] KNQV 66,-13 from DPVK
[U] DP is UNKNOWN
[U] MMFMTN is UNKNOWN
[U] QVMPNM is UNKNOWN
[P] RDSDR is at 13020,14512
[B] SQB is between PRGMFF and BCC
[U] PRGMFF is UNKNOWN
[U] BCC is UNKNOWN
[P] QGGCPM is at 14452,12229
[P] VCBS is at 13049,14883
[B] CBR is between QJQVG and JRW
[U] TWWPNJ is UNKNOWN
[B] MVM is between SFP and DDV
[B] THKC is between VJJ and SQ
[P] VJJ is at 12936,15086
[O] SQ -16,153 from HFB
[B] HGCTFG is between RB and QQCMHR
[U] BBDN is UNKNOWN
[P] BMPJKC is at 12998,15647
[U] GBJJN is UNKNOWN
[O] HJRPCW -81,-126 from FJVDW
[U] FJVDW is UNKNOWN
[P] SCH is at 12652,15601
[B] PM is between JSTH and NWV
[O] JSTH 226,-108 from CGVNS
[U] NWV is UNKNOWN
[O] VQK 92,10 from BNHNPW
[U] BWMDW is UNKNOWN
[P] NRK is at 12941,15493
[P] JJCGCT is at 13268,15710
[U] CGVNS is UNKNOWN
[U] RB is UNKNOWN
[U] QQCMHR is UNKNOWN
[O] BR -226,94 from PNGP
[U] PNGP is UNKNOWN
[B] KHCVT is between FRKKBP and WDGVJ
[O] SFBBHT 125,-268 from HD
[U] HD is UNKNOWN
[P] D is at 14807,12086
[P] NWN is at 14775,12173
[P] WRBNP is at 14839,11999
[B] JKQMB is between MF and SRDR
[P] WFVKP is at 15271,11774
[P] FPKJ is at 15184,11739
[O] DMHC -37,-27 from RM
[U] RM is UNKNOWN
[P] QH is at 15001,11767
[U] DPVK is UNKNOWN
[B] TPNQR is between PTWGH and KB
[U] PTWGH is UNKNOWN
[B] WQMM is between PBC and VVF
[P] RDCT is at 12465,14531
[B] VBCN is between NST and JJCGCT
[B] NST is between KJCR and CHK
[P] HW is at 15266,11273
[P] NPDFG is at 13661,15531
[U] RRQDGT is UNKNOWN
[B] HWV is between WCRCBC and JKDD
[U] TTMSW is UNKNOWN
[O] HB -359,67 from KMBP
[O] KMBP 235,-19 from GTP
[P] J is at 14669,11770
[O] WDTJ 404,377 from DW
[U] NPVBT is UNKNOWN
[U] HHBP is UNKNOWN
[U] FCVMFG is UNKNOWN
[O] DRMB 120,-321 from PVHRH
[O] NJMMRP 233,-27 from SSRKK
[B] QDWP is between NQQT and KVSNBS
[B] MTVFTR is between SG and JQR
[B] GGVSPC is between TWWPNJ and NGP
[O] WQDWTQ -130,-54 from JBRHK
[O] JFG -42,422 from VSWVP
[U] DSMBWN is UNKNOWN
[O] GCK 35,16 from TSJ
[U] NQ is UNKNOWN
[U] MHVBF is UNKNOWN
[B] GFPN is between JCPDJQ and DPDFQ
[U] TNCWR is UNKNOWN
[O] PJPDMS -250,-33 from HTPV
[U] HTPV is UNKNOWN
[B] JBJ is between WPSQB and RM
[O] PS 194,261 from VCB
[U] VCB is UNKNOWN
[P] RQQMB is at 15053,12571
[P] G is at 15210,12684
[B] QGJC is between BHQJJ and GGRMM
[O] BHQJJ 236,34 from SRDR
[O] GTD 11,219 from TDWB
[U] TDWB is UNKNOWN
[P] PTH is at 13468,15753
[O] GDPQ -110,85 from WDDSDK
[P] KN is at 15435,11201
[P] DGJ is at 15512,10976
[P] KFQGJ is at 15358,11426
[U] MJ is UNKNOWN
[P] DDRGS is at 14796,12586
[P] NQVM is at 14812,12183
[P] PDWRT is at 14780,12989
[P] GD is at 14734,12683
[B] CTT is between VGCD and HCHW
[U] GMGM is UNKNOWN
[U] HCHW is UNKNOWN
[B] BT is between FSNB and DP
[U] FSNB is UNKNOWN
[U] TQSKV is UNKNOWN
[O] JRNBHF 91,330 from SSRKK
[B] GCBVQT is between FJVDW and SJT
[B] BHRJJ is between SWTSR and BWF
[U] SWTSR is UNKNOWN
[O] BWF -12,-32 from FN
[P] T is at 14299,12165
[P] FRKMT is at 14416,12122
[P] RMNP is at 14523,11996
[P] NGFKDN is at 14309,12248
[U] JKDD is UNKNOWN
[U] MSMHHB is UNKNOWN
[O] SBMP -81,-40 from HTWQT
[O] HTWQT 2,215 from GWHHVM
[U] SCMM is UNKNOWN
[O] NB 169,-188 from BKWT
[B] WTVG is between MR and RSBB
[B] DGR is between HTSCQ and BM
[U] HN is UNKNOWN
[B] WF is between PB and TCN
[B] HFBPR is between NVHW and MK
[U] FRKKBP is UNKNOWN
[O] RSBB 279,-73 from NBJSC
[U] NBJSC is UNKNOWN
[O] TBRVBM -283,-191 from GHVCD
[U] VDRBJ is UNKNOWN
[U] GSDJS is UNKNOWN
[B] PGJNT is between HDMJ and CPMHN
[U] BCW is UNKNOWN
[O] VCPWJ 308,11 from VM
[P] MWM is at 12784,14783
[O] GRBBW -266,-34 from CCW
[O] WT 197,-101 from BPMCP
[U] BPMCP is UNKNOWN
[O] HM 159,360 from HSBPM
[O] DVQ -35,-16 from DSMBWN
[U] TSJ is UNKNOWN
[P] MMD is at 14184,12921
[B] SNG is between MDN and WQR
[U] PCKNFH is UNKNOWN
[O] HQSHR 8,-118 from PPT
[U] PPT is UNKNOWN
[O] KK 168,263 from BHRJJ
[B] HPBPPN is between BCC and PRGMFF
[B] NVFHB is between DPTKQS and STH
[B] NBDK is between QRWCN and QRDDVC
[U] QRWCN is UNKNOWN
[O] QRDDVC 163,234 from MK
[B] NCDJQN is between THM and QTRNKK
[B] NV is between RHTJMS and FTNBK
[U] KJCR is UNKNOWN
[U] CHK is UNKNOWN
[B] WPSQB is between GCBVQT and RHKSHV
[U] WHKW is UNKNOWN
[O] PBV -180,-55 from MGJRDK
[P] KTT is at 14961,11914
[O] SVS -79,302 from GTD
[P] NW is at 13610,15411
[P] MG is at 12882,15088
[O] VGCD 96,-47 from VBD
[P] SSBWT is at 14769,12557
[P] M is at 14638,12307
[P] PP is at 14900,12807
[P] CCC is at 14824,12423
[P] DVC is at 14606,12354
[P] VV is at 15042,12492
[P] HJ is at 14336,12509
[O] MDFM -19,-33 from RCDG
[U] RCDG is UNKNOWN
[O] SMJTDR -39,-32 from GS
[O] QDTQ -108,246 from VW
[O] WC -92,-10 from BWMDW
[U] BNHNPW is UNKNOWN
[O] CN 182,-52 from WQMM
[B] CFBNGG is between HMK and CRC
[U] HMK is UNKNOWN
[B] CRC is between CCW and NTJGQ
[B] CRMPT is between MH and KTN
[U] DVNMW is UNKNOWN
[P] BV is at 14524,12287
[P] NK is at 14204,12885
[P] DBRKB is at 14414,12758
[P] PMHPG is at 12191,14784
[B] NMH is between NQ and FDGP
[U] FDGP is UNKNOWN
[O] GFDST -135,-165 from MWFNMV
[B] MWFNMV is between FKST and QQ
[B] BK is between NQVRWV and HGCFH
[U] NQVRWV is UNKNOWN
[B] KTWP is between BCH and QWM
[P] GTDVS is at 14275,12443
[U] BFHSN is UNKNOWN
[U] DWWTRN is UNKNOWN
[P] NQNN is at 14965,12069
[P] W is at 14940,12213
[P] GQ is at 14990,11925
[O] KKTQ 115,-192 from SG
[O] RPKJ 136,-172 from QQ
[B] TMVW is between DVNMW and KPPN
[P] MNH is at 12618,16300
[P] VPCG is at 14916,13189
[P] PVK is at 13278,15444
[B] DN is between WK and BSRJNK
[U] NGP is UNKNOWN
[U] WK is UNKNOWN
[O] MRQWQ 223,182 from WG
[P] TRV is at 13805,12357
[P] TPRCF is at 14524,12691
[U] PQQ is UNKNOWN
[B] TKWBP is between MBD and JPJ
[U] JPJ is UNKNOWN
[U] SQN is UNKNOWN
[U] BKWT is UNKNOWN
[B] GTRFB is between NVHW and SGV
[O] RWPDNK 285,-70 from QJSHF
[U] QF is UNKNOWN
[O] HSBPM 211,-204 from PRQFJR
[B] JKSDHF is between SQH and RHTJMS
[U] WHMH is UNKNOWN
[O] JJS 183,31 from VVRWDS
[U] VVRWDS is UNKNOWN
[O] GQHSPR 87,-312 from CP
[P] CDWRQK is at 12636,15547
[P] KKRC is at 13227,15704
[U] NG is UNKNOWN
[B] FQ is between DWWTRN and BFHSN
[U] DMMJWH is UNKNOWN
[P] WQC is at 13360,14956
[O] CDGQBJ -93,389 from PRWNPM
[U] PRWNPM is UNKNOWN
[O] WNFHQ 313,187 from MRJJD
[P] GV is at 14386,12568
[P] KCWGCQ is at 14166,12763
[O] RWTQG -39,-32 from GS
[P] TSSGJV is at 14891,11577
[P] BVGSJJ is at 14943,11607
[P] DQPRJ is at 14995,11637
[P] JRRN is at 13146,15918
[P] N is at 14276,13044
[B] PGWW is between QVMPNM and FMJFDD
[O] FMJFDD -30,-75 from BS
[O] HWGSJT 344,68 from BSRJNK
[O] CFMKH -101,-104 from SQN
[O] CH 145,-294 from VBD
[P] QJHPNR is at 14596,12391
[U] HFB is UNKNOWN
[O] VW 98,41 from FF
[P] HGC is at 14146,12593
[O] SFTQS -80,-63 from FQDFWP
[P] PJJ is at 14842,11883
[P] H is at 14782,11993
[P] HFRD is at 14902,11773
[P] BFM is at 14691,12603
[P] DPTMJJ is at 14613,12649
[U] DSQGG is UNKNOWN
[B] MDVKDT is between HGKDJ and Q
[P] PRD is at 12374,15417
[P] TC is at 14799,12965
[B] MSGDQ is between RS and PW
[B] WMM is between DMHC and WHKW
[P] SNCQK is at 14381,12622
[P] QMGRN is at 15313,11392
[U] VM is UNKNOWN
[P] HNSF is at 14700,12836
[O] NNPG 132,-226 from PCKNFH
[P] GFVGB is at 13467,15607
[U] BMF is UNKNOWN
[P] MBD is at 12879,15658
[B] TTCGSH is between HRKRRT and MDFM
[U] WD is UNKNOWN
[O] SQH -253,42 from VQR
[U] RHTJMS is UNKNOWN
[B] WKKSBF is between DQ and HMK
[U] CHVBWK is UNKNOWN
[U] DQ is UNKNOWN
[O] VVTT -417,166 from WKHHK
[U] BCVGR is UNKNOWN
[P] HVDWJ is at 13006,15212
[B] HFPKWS is between DNQB and HFD
[O] TFSJN -102,-127 from QSB
[U] SMJQQC is UNKNOWN
[P] PNNQWG is at 14698,12906
[P] KDT is at 14803,12208
[O] RVQGF 80,75 from VWR
[O] BGRC 305,-149 from BCVGR
[O] FV 206,-149 from TJPN
[O] WCRCBC -105,44 from PNMPDM
[P] K is at 14348,12565
[U] MK is UNKNOWN
[O] SDWBRF 33,-210 from FNN
[U] DRDD is UNKNOWN
[O] FP -72,27 from CM
[U] CM is UNKNOWN
[U] QPS is UNKNOWN
[P] NSWBFH is at 13554,14940
[P] WPNG is at 13225,14476
[P] CV is at 14174,12786
[B] NCJM is between KGCF and VCPGRT
[U] DPDFQ is UNKNOWN
[O] NHNNC -308,-11 from BCW
[O] PPWVBG -288,-135 from QKCKW
[O] CRG -18,128 from PGWW
[U] MVFFF is UNKNOWN
[B] TM is between BG and BBDN
[U] DJ is UNKNOWN
[O] CVF -159,286 from KSC
[U] PKWWR is UNKNOWN
[P] NJGM is at 14645,12761
[P] VGCVF is at 14494,12742
[P] JN is at 14796,12780
[P] WGNH is at 14067,12193
[P] MGBM is at 14580,13080
[P] FT is at 15171,12178
[O] GB -49,268 from MDDGK
[P] HWN is at 14894,12654
[P] THFFGJ is at 14821,12158
[O] SMW -26,170 from BFBBWR
[O] GGTPH -192,223 from FDGP
[O] KMWWP 192,-257 from PMDBWF
[U] PMDBWF is UNKNOWN
[P] JQPV is at 14943,12494
[P] MD is at 14801,12423
[O] HQTNPM -226,108 from NWV
[P] QKBQ is at 15371,11617
[P] BMDQ is at 15028,11308
[O] VTJFST 89,-3 from VCPGRT
[U] KM is UNKNOWN
[P] WS is at 14726,11997
[U] BTTPCS is UNKNOWN
[U] MKGMB is UNKNOWN
[U] QSB is UNKNOWN
[U] RHKSHV is UNKNOWN
[O] CP 254,24 from CVQVTT
[P] NHK is at 15100,12778
[P] SHOVEL is at 14615,12431
[O] NVHW -163,-234 from QRWCN
[P] CNTM is at 13150,14991
[U] FDVNC is UNKNOWN
[O] MH -216,43 from FJBH
[U] BVK is UNKNOWN
[B] TNVT is between PRC and BTF
[B] BBQHT is between GM and DMQWHV
[U] BTF is UNKNOWN
[U] SRDR is UNKNOWN
[B] KSDFDP is between MV and NPDFG
[O] PBC -257,-470 from CRJ
[U] VVF is UNKNOWN
[P] HSR is at 14322,12302
[U] VQR is UNKNOWN
[B] CCGN is between JKHJKD and QRD
[U] QRD is UNKNOWN
[B] PVHRH is between SCMM and NB
[O] JBPMQ 266,10 from TTMSW
[O] FWHWCT 102,127 from SMJQQC
[P] QP is at 12816,15643
[B] GDJHJ is between JBPMQ and MDDGK
[P] V is at 14644,12525
[B] QW is between DMMJWH and HS
[U] HS is UNKNOWN
[U] GVW is UNKNOWN
[P] MFQKRP is at 14492,13007
[B] PFFGM is between HDB and FWG
[U] FWG is UNKNOWN
[P] CBDJRW is at 14396,12210
[P] NDBF is at 14380,12364
[B] BBKT is between RRQJFR and FWJ
[U] SK is UNKNOWN
[B] SGCKJ is between WHMH and FV
[O] JJGJGK 277,-65 from P
[P] DF is at 13944,15513
[U] KGCF is UNKNOWN
[B] VCPGRT is between KFNHR and VN
[P] CDKC is at 15571,12285
[P] DVDTC is at 15771,12187
[B] SMWWK is between MG and BNWF
[O] MQ -164,102 from SPT
[B] QDK is between KFKRJ and RCDG
[O] KFKRJ 19,33 from HRKRRT
[O] KJBJ -147,135 from VVQBGJ
[O] BNWF -21,39 from GSFJ
[O] DNN 257,470 from VVF
[U] BSRJNK is UNKNOWN
[U] GS is UNKNOWN
[U] THM is UNKNOWN
[U] MDN is UNKNOWN
[B] SFN is between NCJM and RMBMVP
[B] VCWMV is between CRJ and DNN
[U] CRJ is UNKNOWN
[B] GBHCGP is between HWDMJF and KMKP
[U] HDB is UNKNOWN
[O] KFQ -258,40 from KJBJ
[O] TVGKQ -222,47 from CDGQBJ
[U] FNN is UNKNOWN
[B] WCH is between RC and KM
[U] WKWJP is UNKNOWN
[B] MGJRDK is between DF and TCFRW
[B] TCFRW is between WGCP and GHPN
[O] BS 29,265 from NQQ
[B] KDGFJ is between HWDMJF and KMKP
[U] HWDMJF is UNKNOWN
[U] KMKP is UNKNOWN
[B] KB is between KDGFJ and SFN
[P] HDFQJ is at 13356,14859
[B] TQTQCG is between RV and JS
[P] CTS is at 13440,14794
[P] VP is at 14817,12995
[P] RNT is at 14900,13307
[P] NHWCRD is at 14231,12268
[P] GQFB is at 14494,12223
[U] HRKRRT is UNKNOWN
[B] DJVR is between HQTNPM and CGVNS
[U] QHVG is UNKNOWN
[U] QGBMT is UNKNOWN
[P] KHBR is at 14891,12141
[B] QBJMW is between VD and SBB
[B] MR is between QHVG and QGBMT
[O] VPTG 25,271 from WKWJP
[O] BG 192,-257 from PMDBWF
[U] SSRKK is UNKNOWN
[B] QCMG is between BMF and JT
[U] JT is UNKNOWN
[P] HJJ is at 13132,15332
[B] NNCDBQ is between VQR and WBPQW
[P] RBRR is at 14717,12015
[P] R is at 14351,12333
[P] SMB is at 13796,16042
[U] CT is UNKNOWN
[U] MKF is UNKNOWN
[U] FN is UNKNOWN
[P] HFPQK is at 14574,12240
[P] FDS is at 14454,12117
[P] VPDN is at 12864,15593
[O] NPPFQ 289,424 from MSMHHB
[O] GFVT 76,27 from RDS
[O] PJP -167,-189 from KHCVT
[U] HGCFH is UNKNOWN
[O] DDH 197,-101 from BPMCP
[U] PB is UNKNOWN
[U] TCN is UNKNOWN
[U] FF is UNKNOWN
[U] CHRW is UNKNOWN
[B] RQWTTF is between CKJN and WDPJWQ
[U] HT is UNKNOWN
[O] PJ 226,-94 from WD
[P] FBKJ is at 15108,12523
[P] PGJS is at 14650,11782
[U] QQ is UNKNOWN
[O] HWTR -44,289 from FP
[U] JG is UNKNOWN
[B] SCPR is between NKCK and JMVQWG
[U] JMVQWG is UNKNOWN
[P] BD is at 14975,13581
[B] TBN is between RQMTQ and HVS
[U] QJSHF is UNKNOWN
[O] TCSRW -134,88 from GVW
[P] FQPV is at 14463,12165
[B] NRQ is between HD and DQR
[U] DNQB is UNKNOWN
[O] SSGG 60,95 from GRBPR
[U] QWM is UNKNOWN
[O] RKHDBM -72,27 from CM
[U] RNGNV is UNKNOWN
[U] PST is UNKNOWN
[B] WDPJWQ is between KJBJ and HB
[U] JS is UNKNOWN
[U] RV is UNKNOWN
[U] NQQ is UNKNOWN
[P] WNQVV is at 14884,13425
[P] BQK is at 14793,13269
[B] VJH is between NG and SSGG
[P] BJJS is at 14717,12084
[P] FNK is at 12970,14947
[P] FGNF is at 13273,15473
[U] GH is UNKNOWN
[P] PBCPF is at 14838,11989
[U] SG is UNKNOWN
[O] PG 145,346 from HDQJ
[P] KHGR is at 13012,14791
[P] TDQJT is at 14549,12275
[P] HQNSWK is at 14524,12310
[O] JRJTTR 69,98 from RVQGF
[P] KDFNM is at 13347,15478
[B] RC is between VKB and HJRPCW
[B] VHQQKM is between VVRWDS and NQQT
[B] MV is between GWHHVM and VBCN
[U] GWHHVM is UNKNOWN
[U] RRQJFR is UNKNOWN
[U] FWJ is UNKNOWN
[U] MDDGK is UNKNOWN
[P] B is at 15403,11409
[U] FSJQH is UNKNOWN
[U] CCW is UNKNOWN
[U] VBWFKS is UNKNOWN
[U] FDNKS is UNKNOWN
[O] JQRR 29,-61 from DQPMQB
[O] NQQT -183,-31 from MVFFF
[U] KVSNBS is UNKNOWN
[B] GTBJ is between QQCMHR and RB
[P] BMFBKF is at 14239,12464
[O] HFMHKN 72,86 from RGKQV
[O] NKCK 69,-247 from SK
[B] CPB is between RPJVQ and KKRC
[U] VKB is UNKNOWN
[U] SGV is UNKNOWN
[P] QWKQ is at 15217,11750
[U] GJQDG is UNKNOWN
[B] QSDKK is between RNGNV and PST
[P] DJWR is at 13090,15360
[B] HGKDJ is between PNGP and PJ
[O] Q 62,270 from QKFMDG
[O] SJT 81,126 from VKB
[U] VBD is UNKNOWN
[O] FKCMHS 12,32 from SWTSR
[U] VSWVP is UNKNOWN
[P] FQBH is at 12991,14869
[U] QJQVG is UNKNOWN
[O] PRC 71,245 from GMGM
[P] NSSTK is at 13407,15507
[P] STWTD is at 14917,11874
[O] FW 40,194 from FGPMV
[O] PSWKDD -159,286 from KSC
[B] BFD is between TJPN and MW
[U] JRW is UNKNOWN
[O] GBJQJ -46,3 from NST
[B] VTF is between JRW and DKF
[U] DKF is UNKNOWN
[B] QBPFK is between PVK and WT
[O] HFD 67,-80 from SR
[U] JQR is UNKNOWN
[U] FTNBK is UNKNOWN
[P] MPRP is at 14498,12137
[U] DMQWHV is UNKNOWN
[O] NMSCRD 104,18 from FRKKBP
[O] QNC 299,22 from HHBP
[U] KSC is UNKNOWN
[U] PRQFJR is UNKNOWN
[O] NJSF 285,-70 from QJSHF
*/
