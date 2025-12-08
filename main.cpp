// BankSim3000
//
// The purpose of this bank and teller simulation is to help a bank manager to make an informed
// decision on how many tellers to hire at a branch with longer than desired wait times.

#include <iostream>
#include <variant>
#include <vector>
#include <queue>
#include <cassert>
#include <algorithm>
#include <optional>

using namespace std;

const size_t MIN_TELLERS = 1;
const size_t MAX_TELLERS = 5;

// Integer time units.
using Time = int;

// We will be tracking teller state in a variable std::vector.
using TellerIndex = size_t;

// Arrival event containing only the arrival and transaction times.
struct ArrivalEvent 
{
    Time arrivalTime;
    Time transactionTime;
};

// This is a common idiom in FP, wrapping a type in another to yield better
// semantics (meaning) while gaining some static type checking. This stacking can
// usually be optimized out by the compiler. It could also be a provisional
// placeholder for types that might be expanded later.
struct Customer 
{
    ArrivalEvent arrivalEvent;
};

// A departure event including the expected departure time and the
// teller being departed from.
struct DepartureEvent 
{
    Time departureTime;
    TellerIndex tellerIndex;
};

// Either an arrival or departure event. Variant can be thought of as a safer union.
using Event = std::variant<ArrivalEvent, DepartureEvent>;

// Helper function to get the time from either an arrival or departure event.
Time get_event_time(const Event& e) 
{
    if(holds_alternative<ArrivalEvent>(e)) 
    {
        return get<ArrivalEvent>(e).arrivalTime;
    }
    return get<DepartureEvent>(e).departureTime;
}

// A compare functor / function object for the priority queue. Creates a min-heap.
struct CompareEvent 
{
    bool operator()(const Event & e1, const Event & e2) 
    {
        // TODO: Create a min heap by replacing true with a boolean expression. Hint: Consult std::priority_queue.

        Time time_one = get_event_time(e1);
        Time time_two = get_event_time(e2);

        return time_one > time_two;
    }
};

// Models a teller for the simulation. Holds availability and when the teller started to become busy.
// Also, automatically accumulates elapsed busy time.
//
// Hint: Use startWork and stopWork from the event processing methods to track
//       teller activity as events are processed.
class Teller 
{
    private:
        // Optional is an ADT that either holds nothing when the teller isn't
        // busy, represented by nullopt, or a time value of when the teller
        // started working.
        optional<Time> startBusy;
        // Accumulated busy time for the teller.
        Time elapsedTimeBusy;

    public:
        Teller() : startBusy(nullopt), elapsedTimeBusy(0) {}

        bool isAvailable() 
        {
            return !startBusy.has_value();
        }

        void setBusy(Time busyTime)
        {
            startBusy = busyTime;
        }

        void setAvailable()
        {
            startBusy = nullopt;
        }

        void startWork(Time currentTime) 
        {
            startBusy = currentTime;
        }

        void stopWork(Time currentTime) 
        {
            Time elapsedTime = currentTime - startBusy.value();
            elapsedTimeBusy += elapsedTime;
            startBusy = nullopt;
        }

        // Returns the final elapsed time a teller has been working after the simulation is finished.
        Time elapsedTimeWorking() 
        {
            return elapsedTimeBusy;
        }
};

struct SimulationResults 
{
    vector<Time> elapsedTimeBusy;

    // Finds the max teller time and is perhaps proportional to the customer wait time.
    Time maxTellerBusyTime() 
    {
        return *max_element(elapsedTimeBusy.begin(), elapsedTimeBusy.end());
    }

    SimulationResults(vector<Time> elapsedTimeBusy) : elapsedTimeBusy(elapsedTimeBusy) { }
};

// A line of customers waiting to be served by a teller.
using BankLine = queue<Customer>;
// The event priority queue used by the simulation.
using EventQueue = priority_queue<Event, vector<Event>, CompareEvent>;
// A list of arrival events used to start the simulation.
using SimulationInput = vector<ArrivalEvent>;

class BankSim3000 
{
    private:
        // Input is stored locally to help restart the simulation for multiple tellers.
        SimulationInput simulationInput;
        
        // The event queue. Initially this is loaded with the simulation input.
        EventQueue eventQueue;
        
        // The bank line. Initially this is empty.
        BankLine bankLine;

        // One teller simulation state for each teller.
        vector<Teller> tellers;

        // Resets the tellers vector to the requested size and initialized to the default constructor.
        void resetTellers(size_t tellerCount) 
        {
            if(tellerCount != tellers.size()) 
            {
                tellers.reserve(tellerCount);
            }

            tellers.clear();

            for(size_t i=0; i<tellerCount; ++i) 
            {
                tellers.emplace_back();
            }
        }

        // Clears the bank line.
        void clearBankLine() 
        {
            assert(bankLine.empty()); // It should already be cleared after a complete simulation run.
            while(!bankLine.empty()) 
            {
                bankLine.pop();
            }
        }

        // Clears the event queue and initializes it to our input data.
        void setupEventQueue() 
        {
            while(!eventQueue.empty()) 
            {
                eventQueue.pop();
            }
            // TODO: Load all the input data from simulationInput into the event priority queue.
            for (const ArrivalEvent& arrival : simulationInput)
            {
                eventQueue.push(Event{arrival});
            }
        }

        // Sets up the simulation for the given number of tellers.
        void setupSimulation(size_t tellerCount) 
        {
            if(tellerCount < MIN_TELLERS) 
            {
                throw invalid_argument("Teller count must >= 1");
            }
            if(tellerCount > MAX_TELLERS) 
            {
                throw invalid_argument("Teller count must be <= 5");
            }

            setupEventQueue();

            resetTellers(tellerCount);

            clearBankLine();
        }

        // Processes either an arrival or a departure event.
        void processEvent(Time currentTime, const Event & e) 
        {
            if(holds_alternative<ArrivalEvent>(e)) 
            {
                ArrivalEvent arrivalEvent = get<ArrivalEvent>(e);
                processArrival(currentTime, arrivalEvent);
            } 
            else 
            {
                assert(holds_alternative<DepartureEvent>(e));
                DepartureEvent departureEvent = get<DepartureEvent>(e);
                processDeparture(currentTime, departureEvent);
            }
        }

        // Helper used by processArrival.
        // Returns the index of an available teller or nullopt if all are busy.
        optional<size_t> searchAvailableTellers() 
        {
            for(size_t i=0; i<tellers.size(); ++i) 
            {
                if(tellers[i].isAvailable()) 
                {
                    return i;
                }
            }
            return nullopt;
        }

        // Process arrival events.
        //
        // If teller is not available or the bank line is full then we're busy,
        // place customer at the end of the bank line. Otherwise, we weren't
        // busy so start teller work and add a new departure event to the event queue.
        void processArrival(Time currentTime, const ArrivalEvent& arrivalEvent) 
        {
            auto availableTeller = searchAvailableTellers();

            // TODO: Process an arrival event. Don't forget to set a teller to busy if they aren't.
            
            if (!availableTeller.has_value())
            {
                if(bankLine.size() < MAX_TELLERS)
                {
                    bankLine.push(Customer{arrivalEvent});
                    cout << "Teller line is busy, customer joins the queue\n";
                }
                else
                {
                    cout << "Queue line is full\n";
                }
            }
            else
            {
                TellerIndex tellerIndex = availableTeller.value();

                size_t displayIndex = tellerIndex + 1;

                tellers[tellerIndex].setBusy(currentTime);

                Time departureTime = currentTime + arrivalEvent.transactionTime;

                DepartureEvent departureEvent{departureTime, tellerIndex};

                eventQueue.push(Event{departureEvent});

                cout << "Teller " << displayIndex << " started attending the customer at time "
                     << currentTime << " until " << departureTime << "\n";

            }
        }

        // Process departure events.
        //
        // If bank line is empty then the teller should stop working.
        // Otherwise, take the next customer off the bank line and enqueue a new departure
        // event into the event priority queue.
        void processDeparture(Time currentTime, const DepartureEvent& departureEvent) 
        {
            size_t tellerIndex = departureEvent.tellerIndex;

            size_t displayIndex = tellerIndex + 1;

            // TODO: Process a departure event. Don't forget to set a teller to not-working if they are.

            tellers[tellerIndex].setAvailable();

            cout << "Teller " << displayIndex << " is now available " 
                 << currentTime << "\n";
            
            if (!bankLine.empty())
            {
                Customer nextCustomer = bankLine.front();

                bankLine.pop();

                cout << "Customer from queue assigned to teller " << displayIndex
                     << " at time: " << currentTime << "\n";
                
                processArrival(currentTime, nextCustomer.arrivalEvent);
            }
        }

        // Runs the simulation.
        void runSimulation() 
        {
            while(!eventQueue.empty()) 
            {
                // Remove event.
                Event e = eventQueue.top();
                eventQueue.pop();

                processEvent(get_event_time(e), e);
            }
        }

        SimulationResults gatherResults() 
        {
            // Transform is like map in more functional languages. It takes an input vector and fills
            // a new vector with the results of the given lambda function passed as a parameter.
            vector<Time> elapsedTimeBusy(tellers.size());
            transform(tellers.begin(), tellers.end(), elapsedTimeBusy.begin(), [](auto teller) 
            {
                return teller.elapsedTimeWorking();
            });

            return SimulationResults {elapsedTimeBusy};
        }

    public:

        BankSim3000(SimulationInput simulationInput) : simulationInput(simulationInput) { }

        Time maxTellerBusyTime(size_t tellerCount) 
        {
            setupSimulation(tellerCount);

            runSimulation();

            return gatherResults().maxTellerBusyTime();
        }
};

int main() 
{
    // Do not change the input.
    SimulationInput SimulationInput00 = {{20, 6}, {22, 4}, {23, 2}, {30, 3}};

    BankSim3000 bankSim(SimulationInput00);

    cout << "Time waiting with 1 teller: \n" << bankSim.maxTellerBusyTime(1) << endl;
    cout << "Time waiting with 2 tellers: \n" << bankSim.maxTellerBusyTime(2) << endl;
    cout << "Time waiting with 3 tellers: \n" << bankSim.maxTellerBusyTime(3) << endl;
    cout << "Time waiting with 4 tellers: \n" << bankSim.maxTellerBusyTime(4) << endl;
    cout << "Time waiting with 5 tellers: \n" << bankSim.maxTellerBusyTime(5) << endl;

    return 0;
}


/*
A. What number of tellers should the branch manager hire? Explain your reasoning using
the results from the simulation.

    With the given times, the manager should hire three tellers to avoid having customers
wait in the queue. 

B. What kind of simulation is this and why?

    The simulation is a first in, first out queue. As the first customer who arrives, is the 
    first to leave the teller line; the same applies to the waiting line. Of course, assuming
    the process at the teller line is streamlined. 

C. Why use the priority queue for the event queue and a regular queue for the bank
line?

    The priority queue is ordered by the most important hence the event is ordered by what's
    most important, while the bank line is justified by whoever arrives first. 

D. Can you think of any other problems, aside from banking, that an event
simulation could solve? What values would it track?

    Whenever commercial flights are lined up in the runway to take off, having an event simulation
    could assist in having those flights with higher priority placed to takeoff quicker than 
    others. 
    Similarly, traffic lights could in a way detect which streets have higher volumes of traffic, hence
    prioritize flowing the traffic for higher volumes of cars over smaller volumes.

E. Sketch out in pseudo code how one would directly track the customer wait time
instead of the teller busy time.

class Customer
{
    Time arrivalTime;
    Time serviceTime;
    Time transactionTime;

    Time getWaitTime()
    {
        return serviceTime - transactionTime; 
    }
}

void processArrival (Time currentTime, const ArrivalEvent& arrivalEvent)
{
    if(teller_available)
    {
        customer.waitTime=0;
        customer.serviceStartTime = currentTime;
    }
    else 
    {
        bankLine.push(customer);
    }
}

void startServiceFromQueue (Time currentTime, Customer& customer)
{
    customer.serviceStartTime = currentTime;
    customer.waitTime = currentTime - customer.arrivalTime;
    
    totalWait += customer.waitTime;

    if(customer.waitTime > maxWaitTime)
    {
        maxWaitTime = customer.waitTime;
    }
}


F. The starter code always chooses the first teller that isn’t busy, could this effect
the results of the simulation? What could be done instead?

    The type of transactions the tellers are performing are not being considered. One transaction
    could potentially take longer than others. Therefore, the flow of the customer traffic may be expedited
    if a priority-like queue exists for those customers with simple requests versus those with more
    processed requests. 
    

*/
