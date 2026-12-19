/*

	This program tries to all brainfuck (BF) programs that achieve
	a goal with executing at most n instructions.

	The program uses a modified version of BF 
	which has the following 6 intructions:
	> increment data pointer
	< decrement data pointer
	+ increment value at data pointer
	- decrement value at data pointer
	[ if value at data pointer is 0, jump forward to matching ]
	] if value at data pointer is not 0, jump backward to matching [

*/
#include <vector>
#include <iostream>
#include <chrono>
#include <stack>


#define PROGRAM_MAX_SIZE 16
#define MEMORY_SIZE 20
#define EXECUTE_LIMIT 1024

#define OP_COUNT 6
#define OP_INC_PTR 0
#define OP_DEC_PTR 1
#define OP_INC_VAL 2
#define OP_DEC_VAL 3
#define OP_JMP_FWD 4
#define OP_JMP_BCK 5

#define NOT_BEGUN 0
#define START_OFFSET 1
#define MIDDLE 2
#define END_OFFSET 3

#define INPUT_COUNT 0
#define OUTPUT_COUNT 1

#define CONSTANT 0
#define NON_ZERO 0
#define UNKNOWN 0



struct instruction {
	uint8_t opcode;
	uint8_t jmp;
	unsigned int iters;
};

struct program_t {
	instruction ops[PROGRAM_MAX_SIZE]={};
	unsigned int length = 0;
};

struct programState {
	unsigned int dataIndex = 0;
	unsigned int executedOps = 0;
	unsigned int programIndex = 0;

	bool inputUsed = false;

	// used only for continuing the execution of the
	// program from where it left off after previous (runnable)
	// instruction
	uint8_t memory[MEMORY_SIZE] = {0};
	uint8_t memStates[MEMORY_SIZE] = {CONSTANT};
	
	// whether the input of the program affects the dataIndex
	bool isDataIndexConst = true;

	// whether a memory slot's value is always the same (true) or 
	// may be different on different inputs (false)
	bool isMemAtOffsetConst[2*MEMORY_SIZE] = {true};

	// sometimes the dataIndex is set to an unknown value
	// but things are set after that. 
	//
	// for example, if the data index is unknown, and after it "[+]" is ran,
	// relativeMemory[MEMORY_SIZE]=0
	//
	// The size is 2*MEMORY_SIZE because dataIndex 
	// isn't known so "at worst" it can be the last or first 
	// meaning that MEMORY_SIZE amount of memory need to be 
	// allocated in one direction, and since it can be either one,
	// MEMORY_SIZE amount of memory have to be allocated to both directions.
	uint8_t relativeMemory[2*MEMORY_SIZE] = {0};

	// relativeMemoryOffset tells the difference between dataIndex and the last
	// unknown dataIndex value
	//
	// for example, if the data index is unknown x, and after it ">>+" is ran,
	// the relativeMemoryOffset=2 since dataIndex=x+2
	unsigned int relativeMemoryOffset = 0;
};


// used for matching [ and ] instructions
std::stack<unsigned int> jmpFwdStack;

unsigned long opsChecked = 0;

program_t currentProgram={};

// store programs that are found to achieve the given goal
std::vector<program_t> foundPrograms;

bool programStaysWithinLimits = true;

std::string programToText(program_t &p) {
	std::string r="";
	for (unsigned int i = 0; i < p.length; i++) {
		r+="><+-[]"[p.ops[i].opcode];
	}
	return r;
}

void printProgram(program_t &p) {
	std::cout<<programToText(p)<<std::endl;
}

void reverseOp(
	program_t &program,
	programState &state, 
	uint8_t op) {
	//std::cout<<"Reversing: "<<"><+-[]"[op]<<" "<<std::endl;
	state.programIndex--;
	state.executedOps--;
	switch (op) {
		case OP_INC_PTR: state.dataIndex--; return;
		case OP_DEC_PTR: state.dataIndex++; return;
		case OP_INC_VAL: state.memory[state.dataIndex]--; return;
		case OP_DEC_VAL: state.memory[state.dataIndex]++; return;
	}
}

bool runProgram( 
	program_t &program,
	programState &state
) {
	while (
		state.programIndex < program.length
		&& state.dataIndex < MEMORY_SIZE 
		&& state.executedOps < EXECUTE_LIMIT
	) {
		state.executedOps++;

		switch (program.ops[state.programIndex].opcode) {
			case OP_INC_PTR: state.dataIndex++; break;
			case OP_DEC_PTR: state.dataIndex--; break;
			case OP_INC_VAL: state.memory[state.dataIndex]++; break;
			case OP_DEC_VAL: state.memory[state.dataIndex]--; break;
			case OP_JMP_FWD: 
				if (!state.inputUsed && state.dataIndex<INPUT_COUNT) state.inputUsed=true;
				if (state.memory[state.dataIndex]==0) {
					state.programIndex = program.ops[state.programIndex].jmp;
				} 
				break;
			case OP_JMP_BCK:
				if (!state.inputUsed && state.dataIndex<INPUT_COUNT) state.inputUsed=true;
				if (state.memory[state.dataIndex]!=0) {
					program.ops[state.programIndex].iters++;
					state.programIndex = program.ops[state.programIndex].jmp;
				}
				// if the program has a loop which is activated exactly once,
				// fail the program (NOTE: currently this only checks unnested loops)
				else if (!state.inputUsed && jmpFwdStack.size()==0 && program.ops[state.programIndex].iters==0) {
					programStaysWithinLimits=false;
					return false;
				}
				break;
		}
		state.programIndex++;
		
	}

	// return true if the program stayed within the safe limits,
	// otherwise false
	bool passed = (state.dataIndex < MEMORY_SIZE && state.executedOps < EXECUTE_LIMIT);
	
	/*if (program.length==12) {
		std::string d = programToText(program);
		if (d.substr(0,10)=="--[----->+") std::cout<<"Mem:"<<(state.dataIndex < MEMORY_SIZE)<<" Exec: "<<(state.executedOps < EXECUTE_LIMIT)<<" "<<d<<"\n";
	}*/
	
	programStaysWithinLimits = programStaysWithinLimits && passed;
	return passed;
}

bool programAchievesGoal(programState &state) {
	
   /*------------------------------------*
	Validation code comes here. It should
	tell whether this candidate program,
	stored in currentProgram achieves the
	goal, and return true if it does, 
	otherwise false.
	*------------------------------------*/
	//return false;
	runProgram(currentProgram, state);

	// all programs that make memory[0]='h' pass
	if (state.memory[1]=='h') return true;

	return false;
}

unsigned int calcAllowedOps(
	const uint8_t prevOp,
	unsigned int d,
	programState &state,
	const uint8_t edgeBreaker, 
	const uint8_t edgeState,
	const bool ptrNotMovedAfterJmp
) {
	unsigned int allowedOps = 0xFF;
	
	// on edge end allow only edgeBreaker or jumps
	if (edgeState==END_OFFSET) allowedOps=(1<<edgeBreaker) | ((1<<OP_JMP_BCK) | (1<<OP_JMP_FWD));

	// prevent simple useless ops such as "+-", "<>" or "[]"
	// since op codes are paired (0 and 1 represent > and <,
	// 2 and 3 represent + and -, and 4 and 5 represent [ and ]),
	// pairing can be checked by XORing this op and previous op
	// and if they only differ by the last bit, they are a pair.
	allowedOps&=~(1<<(prevOp^1));


	// can't close a bracket if there's none open
	if (jmpFwdStack.size()==0) allowedOps&=~(1<<OP_JMP_BCK);
	
	else{
		// if there's more [ instructions to match than it is possible
		// to match with ] instructions in the remaining space,
		// the program can never reach a valid state, so the generation
		// shouldn't be continued
		if (PROGRAM_MAX_SIZE - d <= jmpFwdStack.size()) {
			allowedOps&=(1<<OP_JMP_BCK);
		}

		// if everything so far is deterministic and the value
		// in current memory slot is 0, then there's no way a
		// loop started here would ever activate
		if (!state.inputUsed && state.memory[state.dataIndex]==0) {
			allowedOps&=~(1<<OP_JMP_BCK);
		}
		
		// if the there's [[ corresponding and the last op is ], don't allow ]]
		else if (prevOp==OP_JMP_BCK && (currentProgram.ops[d-1].jmp==jmpFwdStack.top()+1)) {
			allowedOps&=~(1<<OP_JMP_BCK);
		}
		
		// don't allow [++++] or [----], since they either are longer,
		// less efficient versions of [+] or [-], or they result in an
		// infinite loop.
		// also don't allow loops ending with something like ]++] which
		// cause infinite loops, since after ] value is always 0, after ++ it's 2
		// so at the second ] it can never be 0 and thus it always jumps back.
		else if (
			ptrNotMovedAfterJmp &&
			(
				(jmpFwdStack.top()!=d-2) 
			// also prevent "+" or "-" ops before zeroing loops "[+]" or "[-]"
				|| ((d>2) && (currentProgram.ops[d-3].opcode|1)==(OP_INC_VAL|OP_DEC_VAL))
			)
		) {
			allowedOps&=~(1<<OP_JMP_BCK);
		}
	}

	// the last instruction must end the loop or modify a value,
	// beacuse there's no space to start a new loop, 
	// and shifting data pointer wouldn't change the result,
	// which would make this program equivalent to this program
	// without its' last instruction
	if (d==PROGRAM_MAX_SIZE-1) {
		allowedOps&=(1<<OP_INC_VAL) | (1<<OP_DEC_VAL) | (1<<OP_JMP_BCK);
	}
	return allowedOps;
}

unsigned int updateEdgeStates(
	const uint8_t edgeState,
	const uint8_t edgeBreaker
) {
	// We know that programs >>+>>+<<<< and >>>>+<<+<< function the same,
	// they both add 1 to memory[2] and memory[4]. This can be generalized:
	// Only allow + and - instructions between one type of < or > after each [ or ].
	// In other words after each [ and ] instruction, the first < or > instruction
	// determines the direction of the edge. An edge refers to a sequence of 
	// instructions containing + and - instructions and exactly one type 
	// of < or > instructions per section. 
	//
	// An edge is split into 3 sections:
	// 	1. start offset: a sequence of repeating < or > instructions matching direction
	// 	2. middle: + and - instructions between < or > instructions not matching direction
	// 	3. end offset: < or > instructions matching direction
	//
	// The edge can be ended anytime by a [ or ] instruction
	// 
	// The middle section is the only one actually doing computations, the offset sections
	// just change the offset of the data pointer.
	//
	//                            state breaking/switching characters
	//									|				|
	//									V				V
	//
	// for example:          <<<          +   >>+>+>--->-  <        <
	//               | start offset (-3)  |   middle (+5)  | end offset (-2) |
	
	unsigned int tmp = (edgeState << 4) | edgeState;
	unsigned int edgeStates = (NOT_BEGUN<<(OP_JMP_FWD*4)) | (NOT_BEGUN<<(OP_JMP_BCK*4))
								| (tmp<<8)
								| tmp;
	switch(edgeState) {
		// an edge begins with a < or > operation
		case NOT_BEGUN:
			//edgeStates[OP_DEC_PTR] = START_OFFSET;
			//edgeStates[OP_INC_PTR] = START_OFFSET;
			edgeStates&=0x00FFFF00;
			edgeStates|=(START_OFFSET<<(OP_DEC_PTR*4))|(START_OFFSET<<(OP_INC_PTR*4));
			break;
		
		// the middle of the edge consists of +, - and (< or >) ops.
		// The middle contains the < or > op that is NOT represented 
		// by edgeBreaker, so that when edgeBreaker comes up, the middle
		// of the edge breaks, and thus edge moves into the END_OFFSET state
		case MIDDLE:
			//edgeStates[edgeBreaker] = END_OFFSET;
			edgeStates&=~((0xF)<<(edgeBreaker*4));
			edgeStates|=END_OFFSET<<(edgeBreaker*4);
			break;
			
		// start offset is a sequence of repeating < or > ops,
		// ending with some other op. When the end op is inserted
		// edge middle starts
		case START_OFFSET:
			//for (int i = 0; i<4; i++) {
			//	if (i!=edgeBreaker) edgeStates[i] = MIDDLE;
			//}
			edgeStates=(NOT_BEGUN<<(OP_JMP_BCK*4)) | (NOT_BEGUN<<(OP_JMP_FWD*4))
								| (MIDDLE<<12) | (MIDDLE << 8) | (MIDDLE <<4)
								| MIDDLE;
			edgeStates&=~((0xF)<<(edgeBreaker*4));
			edgeStates|=edgeState<<(edgeBreaker*4);
			break;
	}
	return edgeStates;
}

void generateProgram(
	const unsigned int d, 
		programState &state,
		const uint8_t edgeBreaker=OP_COUNT, 
		const uint8_t edgeState=NOT_BEGUN,
		bool ptrNotMovedAfterJmp=true
		) {
	// stop searching longer programs when 
	// program is at max size
	if (d==PROGRAM_MAX_SIZE) {
		//printProgram(currentProgram);
		return;
	}
	currentProgram.length=d+1;


	uint8_t prevOp = d==0?OP_COUNT+1:currentProgram.ops[d-1].opcode;
	
	unsigned int lastInJmpStack;
	
	unsigned int allowedOps = calcAllowedOps(
								prevOp,
								d,
								state,
								edgeBreaker, 
								edgeState, 
								ptrNotMovedAfterJmp
							);

	unsigned int edgeStates = updateEdgeStates(edgeState, edgeBreaker);
	

	//--------update ptrNotMovedAfterJmp---------
	unsigned int pNMAJs=(1<<OP_JMP_BCK)|(1<<OP_JMP_FWD);
	if (ptrNotMovedAfterJmp) pNMAJs|=(1<<OP_INC_VAL)|(1<<OP_DEC_VAL);
	
	
	for (uint8_t op = 0; op < OP_COUNT; op++) {
		if (((allowedOps>>op)&1)==0) continue; 		
		programState state2=state;
		opsChecked++;
		uint8_t edgeBreaker2 = edgeBreaker;
		uint8_t edgeState2 = (edgeStates>>(op*4))&0xF;
		bool pNMAJ2=(pNMAJs>>op)&1;

		
		if (op<OP_JMP_FWD) {
			if (edgeState==NOT_BEGUN && op<=OP_DEC_PTR) {
				edgeBreaker2 = op^1;
			}
		}else{
			if (op==OP_JMP_FWD) {		
				jmpFwdStack.push(d);
			}else {
				lastInJmpStack = jmpFwdStack.top();
				
				// find the matching [ and set it's jmp to this ]
				currentProgram.ops[d].jmp=lastInJmpStack; 
				currentProgram.ops[d].iters=0;
				jmpFwdStack.pop();
				
				currentProgram.ops[currentProgram.ops[d].jmp].jmp = d;
			}
		}
		



		currentProgram.ops[d].opcode=op;

		
		programStaysWithinLimits=true;
		bool goalAchieved = false;

		// run only programs which are syntaxically correct,
		// meaning that they have an equal amount of [ and ]
		// instructions
		if (jmpFwdStack.size()==0) {
			
			currentProgram.length=d+1;
			// programAchievesGoal calls runProgram 
			// which changes programStaysWithinLimits
			goalAchieved=programAchievesGoal(state2);
			
			if (goalAchieved&&programStaysWithinLimits) {
				foundPrograms.push_back(currentProgram);
			}
			//reverseOp(currentProgram, state2, op);
		}
		
		// if the program causes an infinte (or too long) loop or
		// accesses memory outisde of bounds, discard this program
		if (programStaysWithinLimits&&!goalAchieved) {
			generateProgram(
				d+1, 
				state2, 
				edgeBreaker2, 
				edgeState2, 
				pNMAJ2
			);
			currentProgram.length=d+1;
			programStaysWithinLimits=true;
		}

		// reverse effects of [ and ] instructions before returning,
		// ensuring that the program is in the state it was before
		// testing this instruction
		if (op>=OP_JMP_FWD) {
			if (op==OP_JMP_FWD) {
				jmpFwdStack.pop();
			}else {
				jmpFwdStack.push(lastInJmpStack);
			}
		}
	}
}



int main() {
	programState s = {};
	auto startTime = std::chrono::high_resolution_clock::now();
	generateProgram(0, s);
	auto endTime = std::chrono::high_resolution_clock::now();

	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
	
	for (auto p : foundPrograms) {
		printProgram(p);
	}
	std::cout<<"----------------Stats----------------\n"
		<<"Time taken: " << duration.count() << " ms\n"
		<<"Solutions found: "<<foundPrograms.size()
		<<"\nPrograms cheked: "<<opsChecked
		<<"\nProgram max size: "<< PROGRAM_MAX_SIZE<<std::endl;
	return 0;
}
