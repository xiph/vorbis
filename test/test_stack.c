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

 function: check large vorbis_analysis_wrote calls use the heap

 ********************************************************************/

#include <stdio.h>
#include <string.h>

#ifndef _WIN32
#include <sys/resource.h>
#endif

#include <vorbis/vorbisenc.h>

int main(void)
{
#ifndef _WIN32
  struct rlimit limit;
  limit.rlim_cur=512*1024;
  limit.rlim_max=512*1024;
  if(setrlimit(RLIMIT_STACK, &limit)!=0){
    fprintf(stderr, "setrlimit failed\n");
    return 77;
  }
#endif

  vorbis_info vi;
  vorbis_dsp_state vd;
  int size=260000; /* more than 1 MB of float samples */
  float **buffer;

  vorbis_info_init(&vi);
  if(vorbis_encode_init_vbr(&vi, 2, 44100, 0.5f)){
    fprintf(stderr, "vorbis_encode_init_vbr failed\n");
    vorbis_info_clear(&vi);
    return 1;
  }
  if(vorbis_analysis_init(&vd, &vi)){
    fprintf(stderr, "vorbis_analysis_init failed\n");
    vorbis_info_clear(&vi);
    return 1;
  }

  buffer=vorbis_analysis_buffer(&vd, size);
  if(!buffer){
    fprintf(stderr, "vorbis_analysis_buffer failed\n");
    vorbis_dsp_clear(&vd);
    vorbis_info_clear(&vi);
    return 1;
  }
  memset(buffer[0], 0, size*sizeof(*buffer[0]));
  memset(buffer[1], 0, size*sizeof(*buffer[1]));
  if(vorbis_analysis_wrote(&vd, size)){
    fprintf(stderr, "vorbis_analysis_wrote failed\n");
    vorbis_dsp_clear(&vd);
    vorbis_info_clear(&vi);
    return 1;
  }

  vorbis_dsp_clear(&vd);
  vorbis_info_clear(&vi);
  puts("ok");
  return 0;
}
