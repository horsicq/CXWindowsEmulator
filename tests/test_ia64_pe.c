/* SPDX-License-Identifier: MIT */
#include <xxemul/xxemul.h>
#include <cdisasm/cdisasm_ia64.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define CHECK(x) do { if (!(x)) { fprintf(stderr, "test_ia64_pe:%d: %s\n", __LINE__, #x); return 1; } } while (0)
static void put16(uint8_t *p, size_t i, uint16_t n) { p[i]=(uint8_t)n; p[i+1]=(uint8_t)(n>>8); }
static void put32(uint8_t *p, size_t i, uint32_t n) { put16(p,i,(uint16_t)n); put16(p,i+2,(uint16_t)(n>>16)); }
static void put64(uint8_t *p, size_t i, uint64_t n) { put32(p,i,(uint32_t)n); put32(p,i+4,(uint32_t)(n>>32)); }
static uint64_t get64(const uint8_t *p) { uint64_t x=0; for(unsigned i=0;i<8;i++)x|=(uint64_t)p[i]<<(8*i); return x; }
static void pack(uint8_t *b, unsigned slot, uint64_t word) {
    for(unsigned i=0;i<41;i++){ unsigned bit=5+41*slot+i; b[bit/8]=(uint8_t)((b[bit/8]&~(1u<<(bit%8)))|(((word>>i)&1u)<<(bit%8))); }
}

int main(void)
{
    uint8_t pe[0x400] = {0};
    const size_t opt=0x98, section=0x188;
    xxemul_status status;
    xxemul_ia64_state state;
    uint8_t data[8], mov[16]={0}, call[16]={0};
    uint64_t word,ext,args[]={8,37},ret_args[]={0},mov_args[]={1,8,0},call_args[]={0,1}; unsigned t;
    const cdisasm_ia64_template *templates=cdisasm_ia64_templates();
    xxemul *vm;
    pe[0]='M'; pe[1]='Z'; put32(pe,0x3c,0x80); pe[0x80]='P'; pe[0x81]='E';
    put16(pe,0x84,0x200); put16(pe,0x86,1); put16(pe,0x94,0xf0); put16(pe,0x96,2);
    put16(pe,opt,0x20b); put32(pe,opt+16,0x1100); put64(pe,opt+24,UINT64_C(0x140000000));
    put32(pe,opt+32,0x1000); put32(pe,opt+36,0x200); put32(pe,opt+56,0x2000);
    put32(pe,opt+60,0x200); put16(pe,opt+68,3); memcpy(pe+section,".text",5);
    put32(pe,opt+108,9); put32(pe,opt+112+8*8,0x1100);
    /* Entry is a procedure label containing relocated code and GP VAs. */
    put64(pe,0x300,UINT64_C(0x140001000)); put64(pe,0x308,UINT64_C(0x140001100));
    put32(pe,opt+112+5*8,0x1180); put32(pe,opt+112+5*8+4,12);
    put32(pe,0x380,0x1000); put32(pe,0x384,12); put16(pe,0x388,0xa100); put16(pe,0x38a,0xa108);
    put32(pe,section+8,0x200); put32(pe,section+12,0x1000); put32(pe,section+16,0x200);
    put32(pe,section+20,0x200); put32(pe,section+36,0x60000020);
    /* A benign import-free entry returns 37 in r8 via a real br.ret. */
    for(t=0;t<32;t++) if(templates[t].unit[0]==CDISASM_IA64_UNIT_M && templates[t].unit[1]==CDISASM_IA64_UNIT_L && templates[t].unit[2]==CDISASM_IA64_UNIT_X) break;
    CHECK(t<32 && cdisasm_ia64_form_encode(325,args,2,0,&word,&ext));
    pe[0x200]=(uint8_t)t; pack(pe+0x200,0,UINT64_C(1)<<27); pack(pe+0x200,1,ext); pack(pe+0x200,2,word);
    for(t=0;t<32;t++) if(templates[t].unit[0]==CDISASM_IA64_UNIT_M && templates[t].unit[1]==CDISASM_IA64_UNIT_I && templates[t].unit[2]==CDISASM_IA64_UNIT_B) break;
    CHECK(t<32 && cdisasm_ia64_form_encode(126,ret_args,1,0,&word,&ext));
    pe[0x210]=(uint8_t)t; pack(pe+0x210,0,UINT64_C(1)<<27); pack(pe+0x210,1,UINT64_C(1)<<27); pack(pe+0x210,2,word);
    vm=xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status);
    CHECK(vm && status==XXEMUL_STATUS_OK);
    CHECK(xxemul_get_arch(vm)==XXEMUL_ARCH_IA64 && xxemul_get_mode(vm)==XXEMUL_MODE_IA64);
    CHECK(xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK);
    CHECK(state.ip==UINT64_C(0x140001000) && state.gr[12]!=0 && (state.gr[12]&15)==0);
    CHECK(state.gr[1]==UINT64_C(0x140001100));
    CHECK((state.predicates&1)!=0);
    CHECK(xxemul_start_process(vm,XXEMUL_IMAGE_PE64,"synthetic-ia64.exe",".",0,NULL)==XXEMUL_STATUS_OK);
    CHECK(xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK && state.gr[13]!=0 && (state.gr[12]&15)==0);
    CHECK(xxemul_read_memory(vm,state.gr[13]+0x30,data,8)==XXEMUL_STATUS_OK && get64(data)==state.gr[13]);
    CHECK(xxemul_run(vm,10,NULL)==XXEMUL_STATUS_HALTED && xxemul_process_exit_code(vm)==37);
    xxemul_destroy(vm);
    vm=xxemul_create_image_at(XXEMUL_IMAGE_PE64,pe,sizeof(pe),UINT64_C(0x180000000),&status);
    CHECK(vm && status==XXEMUL_STATUS_OK);
    CHECK(xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK);
    CHECK(state.ip==UINT64_C(0x180001000) && state.gr[1]==UINT64_C(0x180001100));
    xxemul_destroy(vm);
    /* A supported IA-64 import binds to a PLABEL, and its intercepted entry
     * reads the first input from the current register-stack window. */
    put32(pe,opt+112+8,0x1120); put32(pe,opt+112+12,40);
    put32(pe,0x320,0x1150); put32(pe,0x32c,0x1170); put32(pe,0x330,0x1160);
    put64(pe,0x350,0x1190); put64(pe,0x360,0x1190);
    memcpy(pe+0x370,"KERNEL32.dll",13); memcpy(pe+0x392,"ExitProcess",12);
    vm=xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status);
    CHECK(vm && xxemul_start_process(vm,XXEMUL_IMAGE_PE64,"synthetic-ia64.exe",".",0,NULL)==XXEMUL_STATUS_OK);
    CHECK(xxemul_read_memory(vm,UINT64_C(0x140001160),data,8)==XXEMUL_STATUS_OK);
    CHECK(xxemul_read_memory(vm,get64(data),data,8)==XXEMUL_STATUS_OK && !(get64(data)&15));
    CHECK(xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK);
    state.ip=UINT64_C(0x140001000); state.gr[8]=get64(data);
    state.rse_base=0; state.rse_sof=4; state.rse_sol=2; state.gr[34]=37;
    CHECK(cdisasm_ia64_form_encode(682,mov_args,3,0,&word,&ext));
    pack(mov,0,UINT64_C(1)<<27); pack(mov,1,word); pack(mov,2,UINT64_C(1)<<27);
    for(t=0;t<32;t++) if(templates[t].unit[0]==CDISASM_IA64_UNIT_M && templates[t].unit[1]==CDISASM_IA64_UNIT_I && templates[t].unit[2]==CDISASM_IA64_UNIT_B) break;
    CHECK(t<32 && cdisasm_ia64_form_encode(127,call_args,2,0,&word,&ext));
    call[0]=(uint8_t)t; pack(call,0,UINT64_C(1)<<27); pack(call,1,UINT64_C(1)<<27); pack(call,2,word);
    CHECK(xxemul_write_memory(vm,UINT64_C(0x140001000),mov,sizeof(mov))==XXEMUL_STATUS_OK);
    CHECK(xxemul_write_memory(vm,UINT64_C(0x140001010),call,sizeof(call))==XXEMUL_STATUS_OK);
    CHECK(xxemul_set_ia64_state(vm,&state)==XXEMUL_STATUS_OK);
    CHECK(xxemul_run(vm,10,NULL)==XXEMUL_STATUS_HALTED && xxemul_process_exit_code(vm)==37);
    xxemul_destroy(vm);
    /* Unknown imports must never be treated as an implemented API. */
    memcpy(pe+0x392,"OtherAction",12);
    vm=xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status);
    CHECK(vm && xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK);
    { xxemul_ia64_state before=state;
      CHECK(xxemul_start_process(vm,XXEMUL_IMAGE_PE64,"synthetic-ia64.exe",".",0,NULL)==XXEMUL_STATUS_UNSUPPORTED_IMAGE);
      CHECK(xxemul_get_ia64_state(vm,&state)==XXEMUL_STATUS_OK && state.ip==before.ip && state.gr[12]==before.gr[12] && state.gr[13]==before.gr[13] && state.br[0]==before.br[0]);
      CHECK(xxemul_read_memory(vm,UINT64_C(0x140001160),data,8)==XXEMUL_STATUS_OK && get64(data)==0x1190); }
    xxemul_destroy(vm);
    memset(pe+0x320,0,0x60); memset(pe+0x390,0,16);
    /* A malformed import directory must be rejected. */
    put32(pe,opt+112+8,0x1000); put32(pe,opt+112+12,20);
    vm=xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status);
    CHECK(vm && xxemul_start_process(vm,XXEMUL_IMAGE_PE64,"synthetic-ia64.exe",".",0,NULL)==XXEMUL_STATUS_UNSUPPORTED_IMAGE);
    xxemul_destroy(vm); put32(pe,opt+112+8,0); put32(pe,opt+112+12,0);
    put32(pe,opt+16,0x1101);
    CHECK(xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status)==NULL);
    CHECK(status==XXEMUL_STATUS_UNSUPPORTED_IMAGE);
    put32(pe,opt+16,0x1100); put64(pe,0x300,UINT64_C(0x140001001));
    CHECK(xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status)==NULL && status==XXEMUL_STATUS_INVALID_IMAGE);
    put64(pe,0x300,UINT64_C(0x140002000));
    CHECK(xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status)==NULL && status==XXEMUL_STATUS_INVALID_IMAGE);
    put64(pe,0x300,UINT64_C(0x140001000)); put32(pe,opt+112+8*8+4,4);
    CHECK(xxemul_create_image(XXEMUL_IMAGE_PE64,pe,sizeof(pe),&status)==NULL);
    CHECK(status==XXEMUL_STATUS_INVALID_IMAGE);
    return 0;
}
