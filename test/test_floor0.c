/********************************************************************
 *                                                                  *
 * THIS FILE IS PART OF THE OggVorbis SOFTWARE CODEC SOURCE CODE.   *
 * USE, DISTRIBUTION AND REPRODUCTION OF THIS LIBRARY SOURCE IS     *
 * GOVERNED BY A BSD-STYLE SOURCE LICENSE INCLUDED WITH THIS SOURCE *
 * IN 'COPYING'. PLEASE READ THESE TERMS BEFORE DISTRIBUTING.       *
 *                                                                  *
 * THE OggVorbis SOURCE CODE IS (C) COPYRIGHT 1994-2007             *
 * by the Xiph.Org Foundation https://xiph.org/                     *
 *                                                                  *
 ********************************************************************

 function: exercise floor0 setup with out-of-range amplitude bits.
           ampbits is a 6-bit setup-header field (0..63), but the
           amplitude is read with oggpack_read(), which supports at
           most 32 bits, and floor0_inverse1() computed
           (1 << ampbits) - 1 in a signed int: undefined behaviour
           for ampbits >= 31.  Headers claiming ampbits > 32 must be
           rejected; ampbits up to 32 must decode without UB.

 ********************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <ogg/ogg.h>
#include "vorbis/codec.h"

static void build_id_header(oggpack_buffer *opb) {
  int i;
  const char *magic = "vorbis";
  oggpack_writeinit(opb);
  oggpack_write(opb, 0x01, 8);
  for (i = 0; i < 6; i++)
    oggpack_write(opb, magic[i], 8);
  oggpack_write(opb, 0, 32);      /* version */
  oggpack_write(opb, 1, 8);       /* channels */
  oggpack_write(opb, 48000, 32);  /* sample rate */
  oggpack_write(opb, 0, 32);      /* bitrate_upper */
  oggpack_write(opb, 0, 32);      /* bitrate_nominal */
  oggpack_write(opb, 0, 32);      /* bitrate_lower */
  oggpack_write(opb, 6, 4);       /* blocksize_0 = 2^6 = 64 */
  oggpack_write(opb, 6, 4);       /* blocksize_1 = 2^6 = 64 */
  oggpack_write(opb, 1, 1);       /* framing bit */
}

static void build_comment_header(oggpack_buffer *opb) {
  int i;
  const char *magic = "vorbis";
  oggpack_writeinit(opb);
  oggpack_write(opb, 0x03, 8);
  for (i = 0; i < 6; i++)
    oggpack_write(opb, magic[i], 8);
  oggpack_write(opb, 0, 32);      /* vendor string length */
  oggpack_write(opb, 0, 32);      /* user comment list length */
  oggpack_write(opb, 1, 1);       /* framing bit */
}

/*
 * Build a setup header with one minimal codebook (dim=1, entries=2,
 * lookup type 1) and a single floor0 backend using the given ampbits.
 * The rest (times, residues, mappings, modes) is minimal valid config.
 */
static void build_setup_header(oggpack_buffer *opb, int ampbits) {
  int i;
  const char *magic = "vorbis";

  oggpack_writeinit(opb);
  oggpack_write(opb, 0x05, 8);
  for (i = 0; i < 6; i++)
    oggpack_write(opb, magic[i], 8);

  /* 1 codebook (count - 1 = 0) */
  oggpack_write(opb, 0, 8);
  oggpack_write(opb, 0x564342, 24);  /* sync */
  oggpack_write(opb, 1, 16);         /* dim = 1 */
  oggpack_write(opb, 2, 24);         /* entries = 2 */
  oggpack_write(opb, 0, 1);          /* unordered */
  oggpack_write(opb, 0, 1);          /* no unused entries */
  oggpack_write(opb, 0, 5);          /* lengthlist[0] = 1 */
  oggpack_write(opb, 0, 5);          /* lengthlist[1] = 1 */
  oggpack_write(opb, 1, 4);          /* lookup_type = 1 */
  oggpack_write(opb, 0, 32);         /* q_min */
  oggpack_write(opb, 0, 32);         /* q_delta */
  oggpack_write(opb, 0, 4);          /* q_quant - 1 = 0 */
  oggpack_write(opb, 0, 1);          /* q_sequencep */
  oggpack_write(opb, 0, 1);          /* quantvals[0] */
  oggpack_write(opb, 0, 1);          /* quantvals[1] */

  /* Time backends: 1 entry, type 0 */
  oggpack_write(opb, 0, 6);
  oggpack_write(opb, 0, 16);

  /* Floor backends: 1 entry, type 0 (floor0) */
  oggpack_write(opb, 0, 6);          /* count - 1 = 0 */
  oggpack_write(opb, 0, 16);         /* type 0 = floor0 */
  oggpack_write(opb, 1, 8);          /* order */
  oggpack_write(opb, 48000, 16);     /* rate */
  oggpack_write(opb, 128, 16);       /* barkmap */
  oggpack_write(opb, ampbits, 6);    /* ampbits */
  oggpack_write(opb, 100, 8);        /* ampdB */
  oggpack_write(opb, 0, 4);          /* numbooks - 1 = 0 */
  oggpack_write(opb, 0, 8);          /* books[0] = 0 */

  /* Residue backends: 1 entry, type 0 */
  oggpack_write(opb, 0, 6);
  oggpack_write(opb, 0, 16);
  oggpack_write(opb, 0, 24);         /* begin */
  oggpack_write(opb, 0, 24);         /* end */
  oggpack_write(opb, 0, 24);         /* partition_size - 1 */
  oggpack_write(opb, 0, 6);          /* classifications - 1 = 0 */
  oggpack_write(opb, 0, 8);          /* classbook = 0 */
  oggpack_write(opb, 0, 3);          /* low bits of cascade[0] */
  oggpack_write(opb, 0, 1);          /* bitflag = 0 */

  /* Mapping backends: 1 entry, type 0 */
  oggpack_write(opb, 0, 6);
  oggpack_write(opb, 0, 16);
  oggpack_write(opb, 0, 1);          /* submaps flag = 0 */
  oggpack_write(opb, 0, 1);          /* coupling_steps flag = 0 */
  oggpack_write(opb, 0, 2);          /* reserved */
  oggpack_write(opb, 0, 8);          /* time submap */
  oggpack_write(opb, 0, 8);          /* floor submap */
  oggpack_write(opb, 0, 8);          /* residue submap */

  /* Modes: 1 entry */
  oggpack_write(opb, 0, 6);
  oggpack_write(opb, 0, 1);          /* blockflag = 0 */
  oggpack_write(opb, 0, 16);         /* windowtype = 0 */
  oggpack_write(opb, 0, 16);         /* transformtype = 0 */
  oggpack_write(opb, 0, 8);          /* mapping = 0 */

  oggpack_write(opb, 1, 1);          /* framing bit */
}

static ogg_packet make_packet(oggpack_buffer *opb, int b_o_s, int packetno) {
  ogg_packet op;
  memset(&op, 0, sizeof(op));
  op.packet = oggpack_get_buffer(opb);
  op.bytes = oggpack_bytes(opb);
  op.b_o_s = b_o_s;
  op.e_o_s = 0;
  op.granulepos = 0;
  op.packetno = packetno;
  return op;
}

/* Returns 0 on pass, 1 on fail. */
static int run_test(int ampbits, int expect_reject) {
  vorbis_info vi;
  vorbis_comment vc;
  vorbis_dsp_state vd;
  vorbis_block vb;
  oggpack_buffer opb_id, opb_comment, opb_setup;
  ogg_packet op;
  int ret;
  int result = 0;
  /* Audio packet: packet-type bit 0, then a floor0 amplitude of 1
     (a single low bit) at any ampbits width, followed by zeroes:
     book number 0 and a zero codebook entry.  Amplitude 1 keeps
     ampraw positive even at ampbits=32, where an all-ones amplitude
     would truncate to a negative int in the old code and skip the
     (1 << ampbits) computation entirely. */
  unsigned char audio[64];

  printf("  ampbits=%d (expect %s)...\n", ampbits,
         expect_reject ? "setup header rejected" : "accepted, no UB");
  fflush(stdout);

  vorbis_info_init(&vi);
  vorbis_comment_init(&vc);
  build_id_header(&opb_id);
  build_comment_header(&opb_comment);
  build_setup_header(&opb_setup, ampbits);

  op = make_packet(&opb_id, 1, 0);
  ret = vorbis_synthesis_headerin(&vi, &vc, &op);
  if (ret != 0) {
    fprintf(stderr, "    FAIL: id header rejected (ret=%d)\n", ret);
    result = 1;
    goto cleanup;
  }

  op = make_packet(&opb_comment, 0, 1);
  ret = vorbis_synthesis_headerin(&vi, &vc, &op);
  if (ret != 0) {
    fprintf(stderr, "    FAIL: comment header rejected (ret=%d)\n", ret);
    result = 1;
    goto cleanup;
  }

  op = make_packet(&opb_setup, 0, 2);
  ret = vorbis_synthesis_headerin(&vi, &vc, &op);
  if (expect_reject) {
    if (ret == 0) {
      fprintf(stderr, "    FAIL: setup header with ampbits=%d accepted\n",
              ampbits);
      result = 1;
    } else {
      printf("    PASS: setup header rejected (ret=%d)\n", ret);
    }
    goto cleanup;
  }
  if (ret != 0) {
    fprintf(stderr, "    FAIL: setup header rejected (ret=%d)\n", ret);
    result = 1;
    goto cleanup;
  }

  ret = vorbis_synthesis_init(&vd, &vi);
  if (ret != 0) {
    fprintf(stderr, "    FAIL: vorbis_synthesis_init failed (ret=%d)\n", ret);
    result = 1;
    goto cleanup;
  }
  vorbis_block_init(&vd, &vb);

  memset(audio, 0, sizeof(audio));
  audio[0] = 0x02;                   /* type bit 0, amplitude bit 0 = 1 */
  memset(&op, 0, sizeof(op));
  op.packet = audio;
  op.bytes = sizeof(audio);
  op.packetno = 3;
  ret = vorbis_synthesis(&vb, &op);
  printf("    vorbis_synthesis ret=%d\n", ret);
  if (ret != 0) {
    fprintf(stderr, "    FAIL: audio packet rejected (ret=%d)\n", ret);
    result = 1;
  } else {
    printf("    PASS\n");
  }
  vorbis_block_clear(&vb);
  vorbis_dsp_clear(&vd);

cleanup:
  oggpack_writeclear(&opb_id);
  oggpack_writeclear(&opb_comment);
  oggpack_writeclear(&opb_setup);
  vorbis_comment_clear(&vc);
  vorbis_info_clear(&vi);
  return result;
}

int main(int argc, char *argv[]) {
  struct { int ampbits; int expect_reject; } tests[] = {
    { 8,  0 },   /* ordinary valid stream */
    { 31, 0 },   /* 1 << 31 was signed-overflow UB */
    { 32, 0 },   /* 1 << 32 was shift-width UB; oggpack_read max */
    { 33, 1 },   /* beyond oggpack_read's 32-bit limit */
    { 63, 1 },   /* maximum encodable in the 6-bit field */
  };
  int ntests = sizeof(tests) / sizeof(tests[0]);
  int i, start = 0, end = ntests, failures = 0;

  if (argc > 1) {
    start = atoi(argv[1]);
    if (start < 0 || start >= ntests) {
      fprintf(stderr, "Usage: %s [test_index 0..%d]\n", argv[0], ntests - 1);
      return 1;
    }
    end = start + 1;
  }

  printf("Testing floor0 ampbits handling...\n\n");
  for (i = start; i < end; i++) {
    if (run_test(tests[i].ampbits, tests[i].expect_reject) != 0)
      failures++;
  }

  printf("\n%d/%d tests passed.\n", (end - start) - failures, end - start);
  if (failures) {
    fprintf(stderr, "FAIL: %d test(s) failed\n", failures);
    return 1;
  }
  printf("All tests passed.\n");
  return 0;
}
