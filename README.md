"#ACC-COSC-2436-Lab-Four" 

Introduction
     In this lab we’ll be creating the banking simulation described in the textbook in Chapter
13.4. You’re given starter code with the event loop finished, but key bits are
unimplemented. After finishing the implementation, the starter code will print out the time
for various numbers of tellers to finish the given workload. This should tell the manager of
the bank how many tellers to hire to improve the wait time for customers and the working
time of tellers.

     We won’t be implementing our own ADTs, instead we’ll use the ones in the standard library.
The standard library is used heavily within industry and is generally a good choice.
We’ll also be exploring a few new additions to the C++ and the standard library; optional
and variant. Optional and variant are from the world of functional programming (FP) and are
abstract data types that also provide additional control structures for your code. 
These additions require the new C++ 23, so make sure your compiler is set to use this version.
The std::optional helps avoid issues common with pointers in a friendly way that doesn’t
involve checking for nulls. The std::variant is like a union but with better type safety. You’ll
also see transform with lambdas being used in the code, which is like map in functional
programming languages. A lambda is also called an anonymous function, a function
without a name. It’s useful for passing a bespoke function as a parameter, and “first class
citizen” in FP languages. There is an example of this in the starter code.
Functional programming (FP) focuses on using functions to write extensible code whereas
object-oriented (OO) programming uses objects instead. Both existed in the early days of
computing, but FP wasn’t practical at the time due to slow hardware and a requirement for
automatic memory management. Today, most modern languages over a mix of paradigms
to choose from and C++ is no exception.

Part 1: Event Processing
    The code and events largely follow the description in the text. The main difference is the
addition of a vector for tracking multiple tellers and a teller index added to the departing
event; so that we can know which teller is being departed from during event processing.
    Also, methods were added to the teller class to easily track how busy they are. Also note
that we are tracking teller busy time instead of customer wait time under the assumption
that these two values are directly proportional to each other. 
    Your task is to finish the implementation wherever there are TODOs, run the simulation, 
then answer the questions in part 2.

Part 2: Short Answer Questions
You may include these in the main file as comments if you’d like to just turn in one file.
Please include the questions along with your answers as it helps with grading.

A. What number of tellers should the branch manager hire? Explain your reasoning using
the results from the simulation.

B. What kind of simulation is this and why?

C. Why use the priority queue for the event queue and a regular queue for the bank
line?

D. Can you think of any other problems, aside from banking, that an event
simulation could solve? What values would it track?

E. Sketch out in pseudo code how one would directly track the customer wait time
instead of the teller busy time.

F. The starter code always chooses the first teller that isn’t busy, could this effect
the results of the simulation? What could be done instead?
