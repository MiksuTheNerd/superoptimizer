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


#define PROGRAM_MAX_SIZE 14
#define MEMORY_SIZE 10
#define EXECUTE_LIMIT 150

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

// jumpForwardIndexes, bracketsOpened and bracketsClosed 
// are used for finding mathing [ and ] instructions

// contains the indexes of [ commands
unsigned int jumpForwardIndexes[PROGRAM_MAX_SIZE/2+1] = {0}; 

unsigned int bracketsOpened = 0;
unsigned int bracketsClosed = 0;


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

void validateProgram() {
	unsigned int a = 0;
	unsigned int b = 0;
	std::cout<<"Next program length: "<<currentProgram.length<<std::endl;
	for (unsigned int i = 0; i<currentProgram.length; i++) {
		if (currentProgram.ops[i].opcode==OP_JMP_FWD) a++;
		else if (currentProgram.ops[i].opcode==OP_JMP_BCK) b++;
	}
	if (a!=bracketsOpened || b!=bracketsClosed) {
		std::cout<<"Malformed program:";
		printProgram(currentProgram);
		std::cout<<"             real     expected\n"
				 <<"opened       "<<a<<"    "<<bracketsOpened<<"\n"
				 <<"closed       "<<b<<"    "<<bracketsClosed<<"\n";
	}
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

	// all programs that make memory[0]=3 pass
	if (m[0]==3) return true;

	return false;
}

void generateProgram(unsigned int d) {
	// stop searching longer programs when 
	// program is at max size
	if (d==PROGRAM_MAX_SIZE) return;
	currentProgram.length=d+1;

	uint8_t prevOp = d==0?OP_COUNT:currentProgram.ops[d-1].opcode;
	
	for (uint8_t op = 0; op < OP_COUNT; op++) {
		currentProgram.ops[d].opcode=op;

		// if there's more [ instructions to match than it is possible
		// to match with ] instructions in the remaining space,
		// the program can never reach a valid state, so the generation
		// shouldn't be continued
		if (PROGRAM_MAX_SIZE - d <= bracketsOpened-bracketsClosed && op!=OP_JMP_BCK) {
			continue;
		}

		// prevent simple useless ops such as "+-", "<>" or "[]"
		// since op codes are paired (0 and 1 represent > and <,
		// 2 and 3 represent + and -, and 4 and 5 represent [ and ]),
		// pairing can be checked by XORing this op and previous op
		// and if they only differ by the last bit, they are a pair.
		if ((prevOp^op) == 1) continue;

		if (op==OP_JMP_FWD) {
			jumpForwardIndexes[bracketsOpened++]=d;
		}
		else if (op==OP_JMP_BCK) {
			// can't close a bracket if there's none open
			if (bracketsOpened==bracketsClosed) continue;

			// find the matching [ and set it's jmp to this ]
			currentProgram.ops[d].jmp=jumpForwardIndexes[bracketsOpened - ++bracketsClosed];
			currentProgram.ops[currentProgram.ops[d].jmp].jmp = d;

		}

		// run only programs which are syntaxically correct,
		// meaning that they have an equal amount of [ and ]
		// instructions
		if (bracketsOpened==bracketsClosed) {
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
			generateProgram(d+1);
			currentProgram.length=d+1;
			programStaysWithinLimits=true;
		}

		// reverse effects of [ and ] instructions before returning,
		// ensuring that the program is in the state it was before
		// testing this instruction
		if (op==OP_JMP_FWD) {
			bracketsOpened--;
		}else if (op==OP_JMP_BCK){
			bracketsClosed--;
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
		<<"\nProgram max size: "<< PROGRAM_MAX_SIZE<<std::endl;
	return 0;
}
