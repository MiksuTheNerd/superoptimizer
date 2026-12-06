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


#define PROGRAM_MAX_SIZE 15
#define MEMORY_SIZE 10
#define EXECUTE_LIMIT 400

struct instruction {
	uint8_t opcode;
	uint8_t jmp;
};

struct program_t {
	instruction ops[PROGRAM_MAX_SIZE]={};
	unsigned int length = 0;
};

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

// used for matching [ and ] instructions
std::stack<unsigned int> jmpFwdStack;

unsigned long opsChecked = 0;

program_t currentProgram={};

// store programs that are found to achieve the given goal
std::vector<program_t> foundPrograms;

bool programStaysWithinLimits = true;

void printProgram(program_t &p) {
	std::string r="";
	for (unsigned int i = 0; i < p.length; i++) {
		r+="><+-[]"[p.ops[i].opcode];
	}
	std::cout<<r<<std::endl;
}

bool runProgram(
	uint8_t (&memory)[MEMORY_SIZE], 
	program_t &program
) {
	unsigned int dataIndex = 0;
	unsigned int programIndex = 0;
	unsigned int executedOps = 0;

	while (
		programIndex < program.length
		&& dataIndex < MEMORY_SIZE 
		&& executedOps < EXECUTE_LIMIT
	) {
		executedOps++;

		switch (program.ops[programIndex].opcode) {
			case OP_INC_PTR: dataIndex++; break;
			case OP_DEC_PTR: dataIndex--; break;
			case OP_INC_VAL: memory[dataIndex]++; break;
			case OP_DEC_VAL: memory[dataIndex]--; break;
			case OP_JMP_FWD: if (memory[dataIndex]==0) {programIndex = program.ops[programIndex].jmp;} break;
			case OP_JMP_BCK: if (memory[dataIndex]!=0) {programIndex = program.ops[programIndex].jmp;} break;
		}
		programIndex++;
		
	}

	// return true if the program stayed within the safe limits,
	// otherwise false
	bool passed = (dataIndex < MEMORY_SIZE && executedOps < EXECUTE_LIMIT);
	
	programStaysWithinLimits = programStaysWithinLimits && passed;
	return passed;
}

bool programAchievesGoal() {
	
   /*------------------------------------*
	Validation code comes here. It should
	tell whether this candidate program,
	stored in currentProgram achieves the
	goal, and return true if it does, 
	otherwise false.
	*------------------------------------*/
	uint8_t m[MEMORY_SIZE]={0};
	runProgram(m, currentProgram);

	// all programs that make memory[0]='h' pass
	if (m[0]=='h') return true;

	return false;
}

void generateProgram(unsigned int d, uint8_t edgeBreaker=OP_COUNT, uint8_t edgeState=NOT_BEGUN) {
	// stop searching longer programs when 
	// program is at max size
	if (d==PROGRAM_MAX_SIZE) return;
	currentProgram.length=d+1;


	uint8_t prevOp = d==0?OP_COUNT+1:currentProgram.ops[d-1].opcode;
	
	unsigned int lastInJmpStack;
	opsChecked+=OP_COUNT;
	for (uint8_t op = 0; op < OP_COUNT; op++) {
		// prevent simple useless ops such as "+-", "<>" or "[]"
		// since op codes are paired (0 and 1 represent > and <,
		// 2 and 3 represent + and -, and 4 and 5 represent [ and ]),
		// pairing can be checked by XORing this op and previous op
		// and if they only differ by the last bit, they are a pair.
		if ((prevOp^op) == 1) continue;


		// We know that programs >>+>>+<<<< and >>>>+<<+<< function the same,
		// they both add 1 to memory[2] and memory[4]. This can be generalized:
		// Only allow + and - instructions between one type of < or > after each [ or ].
		// In other words after each [ and ] instruction, the first < or > instruction
		// determines the direction of the edge. An edge refers to a sequence of 
		// instructions containing + and - instructions and exactly one type 
		// of < or > instructions per section. An edge is split into 3 sections:
		// 1. start offset: a sequence of repeating < or > instructions matching direction
		// 2. middle: + and - instructions between < or > instructions not matching direction
		// 3. end offset: < or > instructions matching direction
		//
		// The edge can be ended anytime by a [ or ] instruction
		// 
		// The middle section is the only one actually doing computations, the offset sections
		// just change the offset of the data pointer.
		//
		//                            state breaking/swithcing characters
		//									|				|
		//									V				V
		//
		// for example:          <<<          +   >>+>+>--->-  <        <
		//               | start offset (-3)  |   middle (+5)  | end offset (-2) |
		// 

		uint8_t edgeBreaker2 = edgeBreaker;
		uint8_t edgeState2 = edgeState;
		
		if ((op|1) == (OP_JMP_FWD|OP_JMP_BCK)) {
			edgeState2=NOT_BEGUN;
		}else {
			switch(edgeState) {
				// the end offset can only contain edgeBreaker ops
				case END_OFFSET:
					if (op!=edgeBreaker) continue;
					break;
				
				// an edge begins with a < or > operation
				case NOT_BEGUN:
					if ((op|1) == (OP_DEC_PTR|OP_INC_PTR)) {
						edgeBreaker2 = op^1;
						edgeState2=START_OFFSET;
					}
					break;
				// the middle of the edge consists of +, - and (< or >) ops.
				// The middle contains the < or > op that is NOT represented 
				// by edgeBreaker, so that when edgeBreaker comes up, the middle
				// of the edge breaks, and thus edge moves into the END_OFFSET state
				case MIDDLE:
					if ((op|1) == (OP_DEC_PTR|OP_INC_PTR) && op==edgeBreaker) {
						edgeState2=END_OFFSET;
					}
					break;
				// start offset is a sequence of repeating < or > ops,
				// ending with some other op. When the end op is inserted
				// edge middle starts
				case START_OFFSET: 
					if (op != edgeBreaker) edgeState2=MIDDLE;
					break;
			}
		}
		
	

		if (op==OP_JMP_BCK) {
			// can't close a bracket if there's none open
			if (jmpFwdStack.size()==0) continue;
			
			lastInJmpStack = jmpFwdStack.top();
			
			// find the matching [ and set it's jmp to this ]
			currentProgram.ops[d].jmp=lastInJmpStack; 
			jmpFwdStack.pop();
			
			currentProgram.ops[currentProgram.ops[d].jmp].jmp = d;

		}else {
			// if there's more [ instructions to match than it is possible
			// to match with ] instructions in the remaining space,
			// the program can never reach a valid state, so the generation
			// shouldn't be continued
			if (PROGRAM_MAX_SIZE - d <= jmpFwdStack.size()) {
				continue;
			}


			if (op==OP_JMP_FWD) {
				jmpFwdStack.push(d);
			}
		}



		currentProgram.ops[d].opcode=op;
		

		// run only programs which are syntaxically correct,
		// meaning that they have an equal amount of [ and ]
		// instructions
		if (jmpFwdStack.size()==0) {
			// only programs that are have so far stayed within
			// the limits get here, so don't need to explicitly
			// set programStaysWithinLimits=true;
			
			// programAchievesGoal calls runProgram 
			// which changes programStaysWithinLimits
			currentProgram.length=d+1;
			//validateProgram();
			if (programAchievesGoal()&&programStaysWithinLimits) {
				foundPrograms.push_back(currentProgram);
			}
		}
		
		// if the program causes an infinte (or too long) loop or
		// accesses memory outisde of bounds, discard this program
		if (programStaysWithinLimits) {
			generateProgram(d+1, edgeBreaker2, edgeState2);
			currentProgram.length=d+1;
			programStaysWithinLimits=true;
		}

		// reverse effects of [ and ] instructions before returning,
		// ensuring that the program is in the state it was before
		// testing this instruction
		if (op==OP_JMP_FWD) {
			jmpFwdStack.pop();
		}else if (op==OP_JMP_BCK){
			jmpFwdStack.push(lastInJmpStack);
		}
	}
}



int main() {
	auto startTime = std::chrono::high_resolution_clock::now();
	generateProgram(0);
	auto endTime = std::chrono::high_resolution_clock::now();

	auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(endTime - startTime);
	
	/*for (auto p : foundPrograms) {
		printProgram(p);
	}*/
	std::cout<<"----------------Stats----------------\n"
		<<"Time taken: " << duration.count() << " ms\n"
		<<"Solutions found: "<<foundPrograms.size()
		<<"\nPrograms cheked: "<<opsChecked
		<<"\nProgram max size: "<< PROGRAM_MAX_SIZE<<std::endl;
	return 0;
}
