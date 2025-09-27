# Banking_Queue_DS_Assignment1
Code Summary
This program is a discrete-event simulation designed to model and compare two
di􀆯erent customer queuing systems in a bank. The primary goal is to determine which
system is more e􀆯icient by analyzing metrics like the average time a customer spends in
the bank.
The two scenarios simulated are:
1. Single Common Queue: All customers wait in one line and are served by the
next available teller.
2. Separate Queues Per Teller: Each teller has their own dedicated waiting line. An
arriving customer chooses the shortest line.
The simulation is event-driven, meaning the program processes a sorted list of events
(like a customer arriving or a teller finishing service) and jumps the "simulation clock"
forward to the time of the next event. It collects statistics throughout the simulation and
presents a comparative analysis at the end.
How to Compile and Run
You'll need a C compiler like GCC installed on your system to run this code.
1. Save the Code:
Save the code into a file named src.c.
2. Compile the Code:
Open your terminal or command prompt, navigate to the directory where you saved the
file, and run the following command. The -lm flag is important because the code uses
the pow and sqrt functions from the math library.
Bash
gcc src.c -o qSim -lm
This command compiles src.c and creates an executable file named qSim.
3. Run the Program:
Execute the program from the terminal by providing four required arguments:
./qSim <#customers> <#tellers> <simulationTime_min> <averageServiceTime_min>
 <#customers>: The total number of customers to simulate (e.g., 100).
 <#tellers>: The number of tellers available (e.g., 5).
 <simulationTime_min>: The total duration of the simulation in minutes (e.g.,
120). Customers arriving after this time are not processed.
 <averageServiceTime_min>: The average time in minutes it takes a teller to serve
one customer (e.g., 2.5).
Example:
To run a simulation with 100 customers, 5 tellers, over a 120-minute period, with an
average service time of 2.5 minutes, you would use:
Bash
./qSim 100 5 120 2.5
Code Detailing and Logic
Here’s a breakdown of the key components and logic within the code.
Key Data Structures
 struct Customer: Stores all information related to a single customer, including
their arrival time, the time they start being served, their departure time, and total
wait time.
 struct Teller: Represents a bank teller, tracking their current state (is_busy), total
idle time, and the customer they are currently serving.
 struct EventNode: The core of the event-driven model. Each node represents a
future event (customer arrival, service completion, or an idle period ending), its
scheduled time, and a data_id linking it to a specific customer or teller.
 struct CustomerQueue: A standard First-In-First-Out (FIFO) queue implemented
as a linked list to hold customers who are waiting for a teller.
Simulation Flow (The run_simulation function)
1. Initialization:
o Tellers are initialized to a non-busy state.
o An initial Event_Idle_end event is created for each teller at time 0.0. This
makes them available to serve customers right at the start of the
simulation.
o For every customer, an Event_Customer_Arrival is generated with a
random arrival time and inserted into the main event queue.
2. The Main Event Loop:
o The simulation runs in a while loop that continues as long as there are
events in the event_queue.
o In each iteration, the event with the earliest timestamp is removed from
the head of the queue.
o The sim_clock is advanced to the time of this event.
o The event is processed based on its type:
 Event_Customer_Arrival: The process_arrival function is called.
 In Scenario 1 (Single Queue), it checks if any teller is free.
If yes, service starts immediately. If not, the customer is
added to the single common queue.
 In Scenario 2 (Multiple Queues), it calls Shortest_Queue
to find the line with the fewest people. If that line is empty
and the corresponding teller is free, service starts.
Otherwise, the customer joins that queue.
 Service_end: The Service_Calculation function is called.
 The teller is marked as not busy.
 The code then checks for waiting customers. In Scenario 1,
it checks the single queue. In Scenario 2, it first checks the
teller's own dedicated queue, and if that's empty, it checks
all other queues to see if it can serve a waiting customer (a
form of work-stealing).
 If a waiting customer is found, a new service begins. If not,
the Idle_Calculation function is called.
 Event_Idle_end: The Idle_Calculation function is called. This
handles the case where a teller has been idle. It checks the
queues again for any customer who might have arrived during the
idle period. If a customer is found, service starts. If not, a new,
random-length idle period is scheduled for that teller. This
prevents the simulation from getting stuck.
3. Statistics and Cleanup:
o After the event loop finishes, the Stats function is called to calculate and
print the results (average time in bank, max wait time, standard deviation,
teller utilization, etc.).
o All dynamically allocated memory for the queues is freed by
cleanup_queues.
Noteworthy Functions
 insert_event(): This is more than a simple "add to list." It inserts new events into
the event queue while maintaining sorted order by time. This ensures the event
at the head of the list is always the next one to occur, making the event queue a
priority queue.
 Shortest_Queue(): This function implements the logic for customers choosing a
line in the multiple-queue scenario. It's designed to handle ties fairly by
randomly picking one of the queues that share the shortest length.
 Waiting_Customer(): This function is used when a teller becomes free in the
multiple-queue scenario. It randomly picks a non-empty queue, allowing tellers
to help out other busy lines if their own is empty.
 Stats(): This function performs the final calculations. It converts the internal
simulation time (in seconds) to minutes for user-friendly output and computes
both the average and the standard deviation for the time customers spent in the
bank, providing a measure of consistency in the customer experience.
WHEN SINGLE QUEUE IS BETTER:-
Lower Average Wait Times (E􀆯iciency): A single line, by nature, cannot be
bottlenecked by one slow teller or one empty queue. Tellers are constantly serving the
person at the front of the single line, maximizing the utilization of the entire system.
Zero Teller Idle Time (Minimizing Waste): In high-tra􀆯ic scenarios, a teller never has to
wait for a customer. As soon as one teller finishes, they grab the next person from the
front of the line, eliminating unnecessary idle periods.
Perfect Fairness: Everyone who arrives at the same time waits behind the same number
of people. It enforces a strict First-In, First-Out (FIFO) order across all tellers.
Conclusion for Single Queue
The single queue system is superior when the bank is busy (high customer volume)
because it optimizes the tellers' time and minimizes overall system waiting times.
WHEN MULTIPLE QUEUE IS BETTER:-
Increased Wait Time Variance: Because customers must commit to a single line, they
run the risk of choosing the "slow line." Even with the teller hop rule, the average
customer waits longer than they would in a single line because the system is less
centralized.
Higher Teller Idle Time (Fragmentation): If three tellers finish service nearly
simultaneously, they might all check their empty queues and then randomly select
customers from the same single remaining busy queue. This fragmentation can cause
brief moments of unnecessary idle time across the other tellers while the busy queue is
being depleted.
The "Teller Hop" Necessity: The fact that the assignment requires the complex "teller
hop" rule (tellers checking other queues) proves that the multiple queue system is
fundamentally ine􀆯icient on its own; it requires an elaborate workaround to even
approach the e􀆯iciency of the single line.
Conclusion for Multiple Queues
The multiple queue system is generally worse for overall e􀆯iciency and leads to longer
average wait times.
PROBLEMS:-
1.Random time generation
2. whether the teller free or not
3.what if two passangers gets same time
4. how to pass parameters in terminal
5. converting string value to integer and float
6. Generating the GNU graph
