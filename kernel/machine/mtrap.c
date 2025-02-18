#include "kernel/riscv.h"
#include "kernel/process.h"
#include "spike_interface/spike_utils.h"
#include "kernel/elf.h"
#include "string.h"
static void m_get_wrong() {
//我现在要读取current中的file，dir和line
//current是一个process结构体，里面有一个char **dir，一个code_file *file，一个addr_line *line
  //出错地址
  uint64 epc = read_csr(mepc);
  process *p = current;
  char **dir = p->dir;
  code_file *file = p->file;
  addr_line *current_line = p->line;
  int line_ind = p->line_ind;
  //根据epc找到对应的行号
  int i=0;
  for(i=0;i<line_ind,current_line->addr<=epc;i++,current_line++){
    if (current_line->addr == epc) {
      break;
    }
  }
  if (i == line_ind) {
    panic("Wrong at unknown place\n");
  }
  //找到对应的文件
  code_file *current_file = file + current_line->file;
  sprint("Runtime error at %s/%s:%d\n",dir[current_file->dir],current_file->file,current_line->line);
  
  //打开对应文件输出对应出错行的内容
  //readonly
  char *filename = dir[current_file->dir];
  int size = strlen(filename);
  filename[size] = '/';
  strcpy(filename+size+1,current_file->file);
  // sprint("filename:%s\n",filename);

  spike_file_t *f = spike_file_open(filename, 0, 0);
  
  char buf[10000];
  spike_file_read(f, (void *)buf, sizeof(buf));

  int line_file=0;
  int fp=0;
  while(line_file<(current_line->line-1)){
    fp++;
    if(buf[fp]=='\n'){ line_file++; }
  }
  fp++;
  int st=0;
  char ans[1000];
  while(buf[fp]!='\n'){
    ans[st++]=buf[fp];
    fp++;
  }
  ans[st]='\0';
  sprint("%s\n",ans);
  spike_file_close(f);
}

static void handle_instruction_access_fault() { panic("Instruction access fault!"); }

static void handle_load_access_fault() { panic("Load access fault!"); }

static void handle_store_access_fault() { panic("Store/AMO access fault!"); }

static void handle_illegal_instruction() {   
  panic("Illegal instruction!"); 
}

static void handle_misaligned_load() { panic("Misaligned Load!"); }

static void handle_misaligned_store() { panic("Misaligned AMO!"); }

// added @lab1_3
static void handle_timer() {
  int cpuid = 0;
  // setup the timer fired at next time (TIMER_INTERVAL from now)
  *(uint64*)CLINT_MTIMECMP(cpuid) = *(uint64*)CLINT_MTIMECMP(cpuid) + TIMER_INTERVAL;

  // setup a soft interrupt in sip (S-mode Interrupt Pending) to be handled in S-mode
  write_csr(sip, SIP_SSIP);
}

//
// handle_mtrap calls a handling function according to the type of a machine mode interrupt (trap).
//
void handle_mtrap() {
  uint64 mcause = read_csr(mcause);
  m_get_wrong();
  switch (mcause) {
    case CAUSE_MTIMER:
      handle_timer();
      break;
    case CAUSE_FETCH_ACCESS:
      handle_instruction_access_fault();
      break;
    case CAUSE_LOAD_ACCESS:
      handle_load_access_fault();
    case CAUSE_STORE_ACCESS:
      handle_store_access_fault();
      break;
    case CAUSE_ILLEGAL_INSTRUCTION:
      // TODO (lab1_2): call handle_illegal_instruction to implement illegal instruction
      // interception, and finish lab1_2.
      handle_illegal_instruction();

      break;
    case CAUSE_MISALIGNED_LOAD:
      handle_misaligned_load();
      break;
    case CAUSE_MISALIGNED_STORE:
      handle_misaligned_store();
      break;

    default:
      sprint("machine trap(): unexpected mscause %p\n", mcause);
      sprint("            mepc=%p mtval=%p\n", read_csr(mepc), read_csr(mtval));
      panic( "unexpected exception happened in M-mode.\n" );
      break;
  }
}
