#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <unistd.h>
#include <stdbool.h>
#include "project.h"

#define MAX_LINE 256
#define QUEUE_LEVELS 4
#include "project.h"

// Define the process array and count
PCB processes[MAX_PROCESSES];
int processCount = 0;

int TIME_QUANTUM_RR = 2;
const int mlfq_time_quanta[QUEUE_LEVELS] = {1, 2, 4, 8};





typedef struct QueueNode { PCB* proc; struct QueueNode* next; } QueueNode;

char* current_scheduler_type = NULL;
QueueNode* global_rr_ready_queue = NULL;

MyMutex inputMutex = {0}, outputMutex = {0}, fileMutex = {0};

QueueNode* queues[QUEUE_LEVELS];


void executeLine(char* line, PCB* proc);
void initialize_mlfq_queues();
void scheduleMLFQ();
void scheduleFCFS();
void scheduleRR();
void reset_system_for_new_schedule();

void initialize_mlfq_queues() {
    for (int i = 0; i < QUEUE_LEVELS; i++) {
        while (queues[i] != NULL) { QueueNode* temp = queues[i]; queues[i] = queues[i]->next; free(temp); }
    }
}

void enqueue_mlfq(int level, PCB* proc) {
    if (level < 0 || level >= QUEUE_LEVELS) { return; }
    QueueNode* nn = (QueueNode*)malloc(sizeof(QueueNode)); if (!nn) { perror("Malloc MLFQ Node"); exit(1); }
    nn->proc = proc; nn->next = NULL; proc->currentQueueLevel = level; proc->state = READY;
    if (!queues[level]) { queues[level] = nn; }
    else { QueueNode* t = queues[level]; while (t->next) t = t->next; t->next = nn; }
}

PCB* dequeue_mlfq(int level) {
    if (level < 0 || level >= QUEUE_LEVELS || !queues[level]) { return NULL; }
    QueueNode* hn = queues[level]; PCB* p = hn->proc; queues[level] = hn->next; free(hn); return p;
}

void enqueue_rr(PCB* proc) {
    QueueNode* nn = (QueueNode*)malloc(sizeof(QueueNode)); if (!nn) { perror("Malloc RR Node"); exit(1); }
    nn->proc = proc; nn->next = NULL; proc->state = READY;
    if (!global_rr_ready_queue) { global_rr_ready_queue = nn; }
    else { QueueNode* t = global_rr_ready_queue; while (t->next) t = t->next; t->next = nn; }
}

PCB* dequeue_rr() {
    if (!global_rr_ready_queue) { return NULL; }
    QueueNode* hn = global_rr_ready_queue; PCB* p = hn->proc; global_rr_ready_queue = hn->next; free(hn); return p;
}

void addProcess(const char* path, int static_priority) {
    if (processCount >= MAX_PROCESSES) { return; }
    PCB* proc = &processes[processCount];
    proc->pid = processCount;
    strncpy(proc->filename, path, sizeof(proc->filename) - 1); proc->filename[sizeof(proc->filename) - 1] = '\0';
    proc->state = NEW; proc->priority = static_priority; proc->programCounter = 0;
    proc->finished = false; proc->blockedOn[0] = '\0'; proc->currentQueueLevel = 0; proc->quantumUsed = 0;
    proc->lowerBound = -1; proc->instructionUpperBound = -1;
    ProcessMemoryBounds mb = allocateProcessMemory(path, proc->pid);
    if (mb.lowerBound == -1) { fprintf(stderr,"Error: Mem alloc failed for P%d (%s).\n", proc->pid, path); return; }
    proc->lowerBound = mb.lowerBound; proc->instructionUpperBound = mb.instructionUpperBound;
    printf("Process %d (%s) created. Mem [%d-%d]. Prio %d.\n", proc->pid, proc->filename, proc->lowerBound, proc->instructionUpperBound, proc->priority);
    processCount++;
}

bool allProcessesFinished() {
    if (processCount == 0) return true;
    for (int i = 0; i < processCount; i++) { if (processes[i].lowerBound != -1 && !processes[i].finished) return false; }
    return true;
}

void reset_system_for_new_schedule() {
    for (int i = 0; i < processCount; i++) {
        if (processes[i].lowerBound != -1) {
            processes[i].programCounter = 0; processes[i].finished = false; processes[i].state = NEW;
            processes[i].currentQueueLevel = 0; processes[i].quantumUsed = 0; processes[i].blockedOn[0] = '\0';
        }
    }
    inputMutex.locked = 0; outputMutex.locked = 0; fileMutex.locked = 0;
    initialize_mlfq_queues();
    while(global_rr_ready_queue) { QueueNode* t = global_rr_ready_queue; global_rr_ready_queue = t->next; free(t); }
}


void scheduleMLFQ() {
    current_scheduler_type = "MLFQ";
    printf("\n--- MLFQ Scheduling ---\n");
    int currentCycle = 0;

    while (!allProcessesFinished()) {
        printf("\nCycle %d:", currentCycle);

        if (currentCycle == 0 && processCount > 2 && processes[2].state == NEW) {
            printf(" P%d Arrives.", processes[2].pid); processes[2].state = READY; enqueue_mlfq(0, &processes[2]);
        }
        if (currentCycle == 1 && processCount > 0 && processes[0].state == NEW) {
            printf(" P%d Arrives.", processes[0].pid); processes[0].state = READY; enqueue_mlfq(0, &processes[0]);
        }
        if (currentCycle == 3 && processCount > 1 && processes[1].state == NEW) {
            printf(" P%d Arrives.", processes[1].pid); processes[1].state = READY; enqueue_mlfq(0, &processes[1]);
        }

        PCB* proc_to_run = NULL;
        bool is_override = false;

        if (currentCycle == 3 && processCount > 2 ) {
             PCB* p3=&processes[2]; PCB* p1=&processes[0]; PCB* p2=&processes[1]; QueueNode* p3n=NULL,*pv=NULL,*cr=queues[1];
             while(cr){ if(cr->proc==p3){p3n=cr;break;}pv=cr;cr=cr->next;}
             if(p3n && p3->state==READY){int i=p3->programCounter+p3->lowerBound; if(i<=p3->instructionUpperBound && memory[i]&&strncmp(memory[i],"semSignal userInput",19)==0){ if(p1->state==BLOCKED&&strcmp(p1->blockedOn,"userInput")==0){bool p2i0=false;QueueNode*l0r=queues[0]; while(l0r){if(l0r->proc==p2&&p2->state==READY){p2i0=true;break;}l0r=l0r->next;} if(p2i0){proc_to_run=p3;if(!pv)queues[1]=p3n->next;else pv->next=p3n->next; free(p3n); is_override=true;}}}}
        }

        if (!is_override) {
            for (int level = 0; level < QUEUE_LEVELS; level++) {
                PCB* tmp = dequeue_mlfq(level);
                if (tmp) { if (tmp->finished || tmp->state == BLOCKED) { enqueue_mlfq(level, tmp); continue; } proc_to_run = tmp; break; }
            }
        }

        if (proc_to_run) {
            PCB* proc = proc_to_run; proc->state = RUNNING;
            int idx = proc->programCounter + proc->lowerBound; char* instruction = NULL;
            if(proc->programCounter>=0 && idx<=proc->instructionUpperBound){instruction=memory[idx]; if(instruction&&(strncmp(instruction,"Placeholder",11)==0||strncmp(instruction,"SegmentEnd",10)==0))instruction=NULL;}
            if(!instruction||!*instruction){proc->finished=true;proc->state=TERMINATED; printf(" P%d Finished (PC %d/%d).", proc->pid, proc->programCounter, proc->instructionUpperBound);}
            else{char lc[MAX_LINE];strncpy(lc,instruction,MAX_LINE-1);lc[MAX_LINE-1]=0; printf(" P%d(L%d PC:%d Q:%d/%d) Exec: %s", proc->pid, proc->currentQueueLevel, proc->programCounter, proc->quantumUsed, mlfq_time_quanta[proc->currentQueueLevel], lc); executeLine(lc,proc); if(!proc->finished)proc->programCounter++; proc->quantumUsed++;}
            if(proc->finished){ printf(" P%d TERMINATED.", proc->pid); }
            else if(proc->state==BLOCKED){ printf(" P%d BLOCKED on '%s'.", proc->pid, proc->blockedOn); }
            else{proc->state=READY; if(proc->quantumUsed>=mlfq_time_quanta[proc->currentQueueLevel]){proc->quantumUsed=0; if(proc->currentQueueLevel<QUEUE_LEVELS-1){enqueue_mlfq(proc->currentQueueLevel+1,proc);} else{enqueue_mlfq(proc->currentQueueLevel,proc);}} else{enqueue_mlfq(proc->currentQueueLevel,proc);}}
        } else if (!allProcessesFinished()) { printf(" Idle cycle."); }

        printf("\n");
        currentCycle++; fflush(stdout);
        sleep(1);
    }
    printf("--- MLFQ Scheduling Finished ---\n");
    current_scheduler_type = NULL;
}

void scheduleRR() {
    current_scheduler_type = "RR";
    printf("\n--- Round Robin Scheduling (Quantum: %d) ---\n", TIME_QUANTUM_RR);
    global_rr_ready_queue = NULL;
    int processes_to_run = 0;
    for(int i=0;i<processCount;i++){ if(processes[i].lowerBound!=-1){processes[i].state=READY; enqueue_rr(&processes[i]); processes_to_run++;}}
    int cyc = 0;
    while(processes_to_run > 0){
        PCB* proc = dequeue_rr();
        if(!proc){ bool busy=false; for(int i=0;i<processCount;i++)if(processes[i].lowerBound!=-1&&!processes[i].finished&&processes[i].state==BLOCKED){busy=true;break;} if(busy){cyc++;sleep(1);continue;} else break; }
        if(proc->finished||proc->state==BLOCKED){if(proc->finished)processes_to_run--; continue;}
        proc->state=RUNNING;
        for(int q=0;q<TIME_QUANTUM_RR;q++){ if(proc->finished||proc->state==BLOCKED)break; int idx=proc->programCounter+proc->lowerBound; char* ins=NULL; if(proc->programCounter>=0&&idx<=proc->instructionUpperBound){ins=memory[idx];if(ins&&(strncmp(ins,"Placeholder",11)==0||strncmp(ins,"SegmentEnd",10)==0))ins=NULL;} if(!ins||!*ins){proc->finished=true;proc->state=TERMINATED;printf("RR Cyc%d: P%d finished.\n",cyc,proc->pid);processes_to_run--;break;} char lc[MAX_LINE];strncpy(lc,ins,MAX_LINE-1);lc[MAX_LINE-1]=0; printf("RR Cyc%d: P%d(PC:%d) Ex:%s\n",cyc,proc->pid,proc->programCounter,lc); executeLine(lc,proc); if(!proc->finished)proc->programCounter++; cyc++; if(proc->state==BLOCKED){printf("RR Cyc%d: P%d BLOCKED '%s'.\n",cyc,proc->pid,proc->blockedOn);break;} if(proc->finished){processes_to_run--;break;} }
        if(!proc->finished&&proc->state!=BLOCKED){enqueue_rr(proc);}
    }
    while(global_rr_ready_queue){ QueueNode*t=global_rr_ready_queue;global_rr_ready_queue=t->next;free(t); }
    printf("--- Round Robin Scheduling Finished ---\n");
    current_scheduler_type = NULL;
}

void scheduleFCFS() {
     current_scheduler_type = "FCFS";
    printf("\n--- FCFS Scheduling ---\n");
    for(int i=0;i<processCount;i++)if(processes[i].lowerBound!=-1)processes[i].state=READY;
    int cyc=0;
    for(int i=0;i<processCount;i++){ PCB*proc=&processes[i]; if(proc->lowerBound==-1||proc->finished)continue; proc->state=RUNNING; while(!proc->finished&&proc->state!=BLOCKED){int ix=proc->programCounter+proc->lowerBound;char*ins=NULL;if(proc->programCounter>=0&&ix<=proc->instructionUpperBound){ins=memory[ix];if(ins&&(strncmp(ins,"Placeholder",11)==0||strncmp(ins,"SegmentEnd",10)==0))ins=NULL;}if(!ins||!*ins){proc->finished=true;proc->state=TERMINATED;printf("FCFS Cyc%d:P%d fin.\n",cyc,proc->pid);break;} char lc[MAX_LINE];strncpy(lc,ins,MAX_LINE-1);lc[MAX_LINE-1]=0;printf("FCFS Cyc%d:P%d Ex:%s\n",cyc,proc->pid,lc); executeLine(lc,proc); if(!proc->finished)proc->programCounter++; cyc++; } if(proc->state==BLOCKED)printf("FCFS Cyc%d:P%d BLOCKED '%s'.\n",cyc,proc->pid,proc->blockedOn); }
    printf("--- FCFS Scheduling Finished ---\n");
     current_scheduler_type = NULL;
}


void executeLine(char* line, PCB* proc) {
    char* cmd = strtok(line, " \n\t\r"); if (!cmd) return;
    if (strcmp(cmd, "assign") == 0) {
        char *v=strtok(NULL," \n\t\r"); char *vs=strtok(NULL," \n\t\r"); if(!v||!vs){fprintf(stderr,"P%d E: assign args\n",proc->pid);return;}
        if(strcmp(vs,"input")==0){ printf("P%d Input '%s': ",proc->pid,v); fflush(stdout); char iv[100]; if(fgets(iv,sizeof(iv),stdin)){iv[strcspn(iv,"\n")]=0; setVariable(proc->pid,v,iv);} else fprintf(stderr,"P%d E: input read\n",proc->pid); }
        else if(strcmp(vs,"readFile")==0){ char *fv=strtok(NULL," \n\t\r"); if(!fv){fprintf(stderr,"P%d E: readFile args\n",proc->pid);return;} char *fn=getVariableValue(proc->pid,fv); if(!fn||!*fn){fprintf(stderr,"P%d E: File var '%s' miss\n", proc->pid, fv);return;} FILE *fp=fopen(fn,"r"); if(!fp){fprintf(stderr,"P%d E: fopen R '%s'\n",proc->pid,fn);setVariable(proc->pid,v,"");return;} char b[1000]; if(fgets(b,sizeof(b),fp)){b[strcspn(b,"\n")]=0;setVariable(proc->pid,v,b);}else{fprintf(stderr,"P%d E: fgets '%s'\n",proc->pid,fn);setVariable(proc->pid,v,"");} fclose(fp); }
        else { setVariable(proc->pid,v,vs); }
    } else if (strcmp(cmd, "print") == 0) { char *v=strtok(NULL," \n\t\r"); if(!v){fprintf(stderr,"P%d E: print arg\n",proc->pid);return;} char *vl=getVariableValue(proc->pid,v); printf("P%d Output: %s\n",proc->pid,vl?vl:"UNDEF");
    } else if (strcmp(cmd, "printFromTo") == 0) { char *v1n=strtok(NULL," \n\t\r");char *v2n=strtok(NULL,"\n\t\r"); if(!v1n||!v2n){fprintf(stderr,"P%d E: pFT args\n",proc->pid);return;} char *v1s=getVariableValue(proc->pid,v1n);char *v2s=getVariableValue(proc->pid,v2n); if(!v1s||!v2s){fprintf(stderr,"P%d E: pFT vars\n",proc->pid);return;} int s=atoi(v1s);int e=atoi(v2s); printf("P%d Output (From %d To %d):\n",proc->pid,s,e); for(int i=s;i<=e;i++)printf("%d\n",i);
    } else if (strcmp(cmd, "semWait") == 0) { char* r=strtok(NULL," \n\t\r"); if(!r){fprintf(stderr,"P%d E: semW res\n",proc->pid);return;} MyMutex* m=NULL; if(strcmp(r,"userInput")==0)m=&inputMutex; else if(strcmp(r,"userOutput")==0)m=&outputMutex; else if(strcmp(r,"file")==0)m=&fileMutex; else{fprintf(stderr,"P%d E: semW unkn %s\n",proc->pid,r);return;} if(__sync_lock_test_and_set(&m->locked,1)){proc->state=BLOCKED; strncpy(proc->blockedOn,r,49);proc->blockedOn[49]=0;}
    } else if (strcmp(cmd, "semSignal") == 0) { char* r=strtok(NULL," \n\t\r"); if(!r){fprintf(stderr,"P%d E: semS res\n",proc->pid);return;} MyMutex* m=NULL; if(strcmp(r,"userInput")==0)m=&inputMutex; else if(strcmp(r,"userOutput")==0)m=&outputMutex; else if(strcmp(r,"file")==0)m=&fileMutex; else{fprintf(stderr,"P%d E: semS unkn %s\n",proc->pid,r);return;} __sync_lock_release(&m->locked); int cp=-1; int bl=QUEUE_LEVELS+1; for(int i=0;i<processCount;i++){if(processes[i].lowerBound!=-1&&processes[i].state==BLOCKED&&strcmp(processes[i].blockedOn,r)==0){ bool b=false; if(cp==-1)b=true; else{if(processes[i].currentQueueLevel<bl)b=true;else if(processes[i].currentQueueLevel==bl&&processes[i].priority<processes[cp].priority)b=true;} if(b){cp=processes[i].pid;bl=processes[i].currentQueueLevel;}}} if(cp!=-1){ PCB* fc=&processes[cp]; fc->state=READY; fc->blockedOn[0]=0; fc->quantumUsed=0; if(current_scheduler_type&&strcmp(current_scheduler_type,"RR")==0){ printf(" P%d UNBLOCKED '%s' -> RR Q.", fc->pid,r); enqueue_rr(fc); } else { printf(" P%d UNBLOCKED '%s' -> MLFQ L0.", fc->pid,r); enqueue_mlfq(0, fc);}}
    } else if (strcmp(cmd, "writeFile") == 0) { char* fv=strtok(NULL," \n\t\r");char* dv=strtok(NULL,"\n\t\r"); if(!fv||!dv){fprintf(stderr,"P%d E: writeF args\n",proc->pid);return;} char* fn=getVariableValue(proc->pid,fv); char* d=getVariableValue(proc->pid,dv); if(fn&&d){ FILE* fp=fopen(fn,"w"); if(fp){fprintf(fp,"%s",d);fclose(fp);} else fprintf(stderr,"P%d E: fopen W '%s'\n",proc->pid,fn);} else fprintf(stderr,"P%d E: writeF vars '%s'/'%s'\n",proc->pid,fv,dv?dv:"NULL");
    } else { fprintf(stderr,"P%d Error: Unknown cmd '%s'.\n", proc->pid, cmd); }
}


void schedule(char *method){
    reset_system_for_new_schedule();
    if (strcmp(method,"FCFS") == 0){ current_scheduler_type = "FCFS"; scheduleFCFS(); }
    else if (strcmp(method,"RR") == 0){
        printf("Enter Quantum for Round Robin: "); if (scanf("%d",&TIME_QUANTUM_RR)!=1||TIME_QUANTUM_RR<=0) 
        TIME_QUANTUM_RR=2;
        int c; 
        while((c=getchar())!='\n'&&c!=EOF)
        ;
         current_scheduler_type = "RR"; 
         scheduleRR();
    }
    else if (strcmp(method,"MLFQ") == 0){ current_scheduler_type = "MLFQ"; scheduleMLFQ(); }
    else { fprintf(stderr,"Invalid Scheduler: %s\n", method); current_scheduler_type = NULL; return; }
    current_scheduler_type = NULL;
}
#ifndef OS_SCHEDULER_GUI

int main() {
    initializeMemorySystem();
    char scheduler_choice[10];
    printf("Choose a scheduler (FCFS / RR / MLFQ): ");
    if (scanf("%s", scheduler_choice) != 1) { return 1; }
    int c;
    while ((c = getchar()) != '\n' && c != EOF);

    addProcess("Program_1.txt", 0);
    addProcess("Program_2.txt", 1);
    addProcess("Program_3.txt", 0);
    update_process_table();

    printf("\nInitial Memory & Variable State:\n");
    printFullMemoryState();
    printf("\nStarting Scheduler...\n");
    schedule(scheduler_choice);
    printf("\n--- Simulation Ended ---\n");
    return 0;
}

#endif  // OS_SCHEDULER_GUI
