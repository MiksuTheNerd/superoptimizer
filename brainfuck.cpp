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

#define PROGRAM_MAX_SIZE 10
#define MEMORY_SIZE 10
#define EXECUTE_LIMIT 150

struct instruction {
	uint8_t opcode;
	uint8_t jmp;
}

#define program_t instruction[PROGRAM_MAX_SIZE];

#define memory_t uint8_t[MEMORY_SIZE]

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


program_t currentProgram = {};


bool runProgram(unsigned int programLength, memory_t &memory, program_t &program) {
	unsigned int dataIndex = 0;
	unsigned int programIndex = 0;
	unsigned int executedOps = 0;

	while (
		programIndex < programLength
		&& dataIndex < MEMORY_SIZE 
		&& executedOps < EXECUTE_LIMIT
	) {
		executedOps++;

		switch (program[programIndex].opcode) {
			case OP_INC_PTR: dataIndex++; break;
			case OP_DEC_PTR: dataIndex--; break;
			case OP_INC_VAL: memory[dataIndex]++; break;
			case OP_DEC_VAL: memory[dataIndex]--; break;
			case OP_JMP_FWD: if (memory[dataIndex]==0) {programIndex = program[programIndex].jmp;} break;
			case OP_JMP_FWD: if (memory[dataIndex]!=0) {programIndex = program[programIndex].jmp;} break;
		}
		programIndex++;
		
	}

	// return true if the program stayed within the safe limits,
	// otherwise false
	return (dataIndex < MEMORY_SIZE && executedOps < EXECUTE_LIMIT);
}

bool programAchievesGoal(unsigned int d) {
	
   /*------------------------------------*
	Validation code comes here. It should
	tell whether this candidate program,
	stored in currentProgram achieves the
	goal, and return true if it does, 
	otherwise false
	*------------------------------------*/
	runProgram(d, {}, currentProgram);

	return false;
}

int generateProgram(unsigned int d, uint8_t op) {

	currentProgram[d].opcode=op;


	// if there's more [ instructions to match than it is possible
	// to match with ] instructions in the remaining space,
	// the program can never reach a valid state, so the generation
	// shouldn't be continued
	if (PROGRAM_MAX_SIZE - d < bracketsOpened-bracketsClosed && op!=OP_JMP_BCK) {
		return;
	}

	if (op==OP_JMP_FWD) {
		jumpForwardIndexes[bracketsOpened++]=d;
	}
	else if (op==OP_JMP_BCK) {
		// can't close a bracket if there's none open
		if (bracketsOpened==bracketsClosed) return;

		// find the matching [ and set it's jmp to this ]
		currentProgram[d].jmp=jumpForwardIndexes[bracketsClosed++];
		currentProgram[currentProgram[d].jmp].jmp = d;

	}

	// run programs which aren syntaxically correct,
	// meaning that they have an equal amount of [ and ]
	// instructions
	if (bracketsOpened==bracketsClosed) {
		if (programAchievesGoal(d)) {
			foundPrograms.push_back({d, currentProgram});
		}
	}

	// if the program is not at max length, continue it
	if (d<PROGRAM_MAX_SIZE) {
		for (unsigned int i = 0; i < OP_COUNT; i++) {
			generateProgram(d+1, i);
		}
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

int main() {
	return 0;
}
