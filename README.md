# superoptimizer

> [!warning]
> The real goal of this project is to learn and experiment which means
> this project is never meant to reach a finished state. It tries to pursue
> the (almost) impossible and will likely demonstrate the many reasons it
> is considered (almost impossible). After a while, I'll lose interest and
> move on to another side project, but maybe I'll come back to this later.
> I'll try to document my experiments clearly in the hopes
> that it may help other people interested in the topic.

This project experiments with generating a program using brute force. 
Generating programs of length $l$ using an instruction set with $n$, 
there are $n^l$ combinations of instructions to search through. The aim
is to find out groups of programs that don't have to be checked at all.

Those programs may, for example,
- do useless stuff (for example they include instructions
such as `A=A+0;` or `A=A+1;A=A-1;` )
- do unrelated/independent stuff in different order
(for example `A=C+2;B=D\*E` and `B=D\*E; A=C+2;` do the same things, just
in different order).
- use uninitialized memory/registers
- use equivalent instructions (`A=A<<1;` has the same effect as `A=A*2`)
- generate unused results that just get overwritten

By eliminating irrelevant cases, the generation process becomes much faster.


## Brainfuck

I use a modified version of brainfuck for my first experiments. It has only
6 instructions: 
```
> increment data pointer
< decrement data pointer
+ increment value at data pointer
- decrement value at data pointer
[ if value at data pointer is 0, jump forward to matching ]
] if value at data pointer is not 0, jump backward to matching [
```

I've so far managed to bring the amount of programs generated and checked
to around instead $3.9^l$ instead of $6^l$, where 6 comes from the number
of instructions in the Brainfuck programming language.

Since the language is very simple, it is easy to generate and there are many
easy optimizations. My hope is that it will teach me some useful stuff that
I can use for later experimenting with something a bit more complex, such as
the MIPS instruction set.

