#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>

#define CUSTOMER_LIMIT 100
#define TELLER_LIMIT 10
#define MIN_IDLE_TIME 1.0
#define MAX_IDLE_TIME 150.0

#define Event_Customer_Arrival 1
#define Service_end 2
#define Event_Idle_end 3


float G_SIMTIME = 0.0;
float G_AVG_SERVICETIME = 0.0;

struct Customer {
    int id;
    float arrival_time;
    float start_service_time;
    float departure_time;
    float service_duration;
    float wait_time;
};

struct Teller {
    int id;
    int is_busy;
    float total_idle_time;
    float Last_free;
    float Total_Servicetime;
    struct Customer *current_customer;
};

struct EventNode {
    int type; 
    float time;
    int data_id;
    struct EventNode *next;
};

struct CustomerNode {
    struct Customer *customer;
    struct CustomerNode *next;
};

struct CustomerQueue {
    struct CustomerNode *head;
    struct CustomerNode *tail;
    int count;
};

float random_arrival_time() {
    return G_SIMTIME * ((float)rand() / (float)RAND_MAX);
}

float random_idle_time() {
    float range_width = MAX_IDLE_TIME - MIN_IDLE_TIME;
    return MIN_IDLE_TIME + ((float)rand() / (float)RAND_MAX) * range_width;
}

float random_service_time() {
    return 2.0 * G_AVG_SERVICETIME * ((float)rand() / (float)RAND_MAX);
}

void insert_event(struct EventNode **head, struct EventNode *newNode) {
    if (*head == NULL || newNode->time < (*head)->time) {
        newNode->next = *head;
        *head = newNode;
    } else {
        struct EventNode *current = *head;
        while (current->next != NULL && current->next->time <= newNode->time) {
            current = current->next;
        }
        newNode->next = current->next;
        current->next = newNode;
    }
}

struct EventNode *delete_event(struct EventNode **head) {
    struct EventNode *node = *head;
    if (node) {
        *head = node->next;
    }
    return node;
}

void Insert_Customer(struct CustomerQueue *queue, struct Customer *customer) {
    struct CustomerNode *newNode = (struct CustomerNode *)malloc(sizeof(struct CustomerNode));
    if (newNode == NULL) { exit(1); }
    newNode->customer = customer;
    newNode->next = NULL;

    if (queue->tail == NULL) {
        queue->head = newNode;
        queue->tail = newNode;
    } else {
        queue->tail->next = newNode;
        queue->tail = newNode;
    }
    queue->count++;
}

struct Customer *delete_customer(struct CustomerQueue *queue) {
    if (queue->head == NULL) {
        return NULL;
    }
    struct CustomerNode *node = queue->head;
    struct Customer *customer = node->customer;
    queue->head = node->next;
    if (queue->head == NULL) {
        queue->tail = NULL;
    }
    free(node);
    queue->count--;
    return customer;
}

int Free_Teller(struct Teller tellers[], int num_tellers) {
    for (int i = 0; i < num_tellers; i++) {
        if (tellers[i].is_busy == 0) {
            return i;
        }
    }
    return -1;
}

int Shortest_Queue(struct CustomerQueue queues[], int num_tellers, int *Random_num) {
    int shortest_length = queues[0].count;
    int shortest_indices[TELLER_LIMIT];
    int count = 0;

    for (int i = 1; i < num_tellers; i++) {
        if (queues[i].count < shortest_length) {
            shortest_length = queues[i].count;
        }
    }

    for (int i = 0; i < num_tellers; i++) {
        if (queues[i].count == shortest_length) {
            shortest_indices[count++] = i;
        }
    }

    *Random_num = shortest_indices[rand() % count];
    return shortest_length;
}

int Waiting_Customer(struct CustomerQueue queues[], int num_tellers, int *queue_num) {
    int available_queues[TELLER_LIMIT];
    int count = 0;

    for (int i = 0; i < num_tellers; i++) {
        if (queues[i].count > 0) {
            available_queues[count++] = i;
        }
    }

    if (count > 0) {
        *queue_num = available_queues[rand() % count];
        return 1;
    }

    *queue_num = -1;
    return 0;
}

void start_service(float clock, struct Customer *customer, struct Teller *teller, struct EventNode **event_queue) {
    teller->is_busy = 1;
    teller->total_idle_time += clock - teller->Last_free;
    teller->current_customer = customer;

    customer->start_service_time = clock;
    customer->wait_time = customer->start_service_time - customer->arrival_time;
    customer->service_duration = random_service_time();
    customer->departure_time = clock + customer->service_duration;
    
    teller->Total_Servicetime += customer->service_duration;

    struct EventNode *end_event = (struct EventNode *)malloc(sizeof(struct EventNode));
    if (end_event == NULL) { exit(1); }
    end_event->type = Service_end;
    end_event->time = customer->departure_time;
    end_event->data_id = teller->id; 
    insert_event(event_queue, end_event);
}

void process_arrival(float clock, struct Customer *customer, struct Teller tellers[], int num_tellers, struct EventNode **event_queue, struct CustomerQueue *waiting_queue, int scenario) {
    int teller_num = -1;
    
    if (scenario == 1) {
        teller_num = Free_Teller(tellers, num_tellers);
        if (teller_num == -1) {
            Insert_Customer(waiting_queue, customer);
        }
    } else {
        int shortest_queue_num = 0;
        int shortest_length = Shortest_Queue(waiting_queue, num_tellers, &shortest_queue_num); 
        
        if (shortest_length == 0) {
            teller_num = shortest_queue_num; 
        } else {
            Insert_Customer(&waiting_queue[shortest_queue_num], customer);
        }
    }

    if (teller_num != -1) {
        start_service(clock, customer, &tellers[teller_num], event_queue);
    }
}

void Idle_Calculation(float clock, struct Teller *teller, struct EventNode **event_queue, struct CustomerQueue *waiting_queue, int num_tellers, int scenario) {
    if (teller->is_busy == 1) return; 

    teller->Last_free = clock; 

    struct Customer *next_customer = NULL;
    int source_queue_num;

    if (Waiting_Customer(waiting_queue, scenario == 1 ? 1 : num_tellers, &source_queue_num)) {
        if (scenario == 1) {
            next_customer = delete_customer(waiting_queue);
        } else {
            next_customer = delete_customer(&waiting_queue[source_queue_num]);
        }
    }

    if (next_customer != NULL) {
        start_service(clock, next_customer, teller, event_queue);
    } else {
        struct EventNode *idle_event = (struct EventNode *)malloc(sizeof(struct EventNode));
        if (idle_event == NULL) { 
            exit(1); 
        }
        idle_event->type = Event_Idle_end;
        idle_event->time = clock + random_idle_time();
        idle_event->data_id = teller->id;
        insert_event(event_queue, idle_event);
    }
}

void Service_Calculation(float clock, struct Teller *teller, struct EventNode **event_queue, struct CustomerQueue *waiting_queue, int num_tellers, int scenario) {
    struct Customer *next_customer = NULL;

    teller->is_busy = 0;
    teller->current_customer = NULL;
    teller->Last_free = clock; 

    if (scenario == 1) {
        if (waiting_queue->count > 0) {
            next_customer = delete_customer(waiting_queue);
        }
    } else {
        if (waiting_queue[teller->id].count > 0) {
            next_customer = delete_customer(&waiting_queue[teller->id]);
        } else {
            int source_queue_num;
            if (Waiting_Customer(waiting_queue, num_tellers, &source_queue_num)) {
                next_customer = delete_customer(&waiting_queue[source_queue_num]);
            }
        }
    }

    if (next_customer != NULL) {
        start_service(clock, next_customer, teller, event_queue);
    } else {
        Idle_Calculation(clock, teller, event_queue, waiting_queue, num_tellers, scenario);
    }
}

void cleanup_queues(struct CustomerQueue *queues, int num_queues) {
    for (int q = 0; q < num_queues; q++) {
        struct CustomerNode *current = queues[q].head;
        while (current != NULL) {
            struct CustomerNode *temp = current;
            current = current->next;
            free(temp);
        }
        queues[q].head = queues[q].tail = NULL;
        queues[q].count = 0;
    }
}

void Stats(struct Customer all_customers[], int num_customers, float total_sim_time, struct Teller tellers[], int num_tellers, int scenario) {
    float Time_in_bank = 0.0;
    float max_wait = 0.0;
    float Total_Servicetime = 0.0;
    float total_idle_time = 0.0;
    int Service_provided = 0;

    for (int i = 0; i < num_customers; i++) {
        if (all_customers[i].departure_time > 0.0) {
            Time_in_bank += all_customers[i].departure_time - all_customers[i].arrival_time;
            Total_Servicetime += all_customers[i].service_duration;
            if (all_customers[i].wait_time > max_wait) {
                max_wait = all_customers[i].wait_time;
            }
            Service_provided++;
        }
    }

    for(int i = 0; i < num_tellers; i++) {
        total_idle_time += tellers[i].total_idle_time;
        if (tellers[i].is_busy == 0) {
            total_idle_time += total_sim_time - tellers[i].Last_free;
        }
    }
    
    float Final_sim_time = total_sim_time * (1.0 / 60.0);
    float Final_Time_in_bank = Time_in_bank * (1.0 / 60.0);
    float Final_max_wait = max_wait * (1.0 / 60.0);
    float Final_Total_Servicetime = Total_Servicetime * (1.0 / 60.0);
    float Final_total_idle_time = total_idle_time * (1.0 / 60.0);

    float avg_time_in_bank = (Service_provided > 0) ? Time_in_bank / Service_provided : 0.0;
    float Final_avg_time_in_bank = avg_time_in_bank * (1.0 / 60.0);
    
    float sum_of_squares = 0.0;
    for (int i = 0; i < num_customers; i++) {
        if (all_customers[i].departure_time > 0.0) {
             float time_in_bank = all_customers[i].departure_time - all_customers[i].arrival_time;
             sum_of_squares += pow(time_in_bank - avg_time_in_bank, 2);
        }
    }
    float std_dev = (Service_provided > 1) ? sqrt(sum_of_squares / (Service_provided - 1)) : 0.0;
    float Final_std_dev = std_dev * (1.0 / 60.0);
    
    printf("\n--- Results for Scenario %d (%s) ---\n", scenario, (scenario == 1) ? "Single Common Queue" : "Separate Queues Per Teller");
    printf("Total Customers Served: %d\n", Service_provided);
    printf("Number of Tellers: %d\n", num_tellers);
    printf("Total Simulation Time: %.2f minutes\n", Final_sim_time);
    
    printf("\nAverage Time Spent in Bank: %.2f minutes\n", Final_avg_time_in_bank);
    printf("Standard Deviation (Time in Bank): %.2f minutes\n", Final_std_dev);
    printf("Maximum Wait Time (Arrival to Service Start): %.2f minutes\n", Final_max_wait);
    printf("Total Teller Service Time: %.2f minutes\n", Final_Total_Servicetime);
    printf("Total Teller Idle Time: %.2f minutes\n", Final_total_idle_time);
}

float run_simulation(int num_customers, int num_tellers, int scenario, struct Customer all_customers[]) {
    struct Teller tellers[TELLER_LIMIT];
    struct EventNode *event_queue = NULL;
    struct CustomerQueue single_queue;
    struct CustomerQueue Multiple_Queues[TELLER_LIMIT];
    
    float sim_clock = 0.0;

    single_queue.head = single_queue.tail = NULL;
    single_queue.count = 0;

    for (int i = 0; i < num_tellers; i++) {
        tellers[i].id = i;
        tellers[i].is_busy = 0;
        tellers[i].total_idle_time = 0.0;
        tellers[i].Last_free = 0.0;
        tellers[i].Total_Servicetime = 0.0;
        tellers[i].current_customer = NULL;

        Multiple_Queues[i].head = Multiple_Queues[i].tail = NULL;
        Multiple_Queues[i].count = 0;
        
        struct EventNode *idle_event = (struct EventNode *)malloc(sizeof(struct EventNode));
        if (idle_event == NULL) { exit(1); }
        idle_event->type = Event_Idle_end;
        idle_event->time = 0.0;
        idle_event->data_id = i;
        insert_event(&event_queue, idle_event);
    }

    for (int i = 0; i < num_customers; i++) {
        struct Customer *customer = &all_customers[i];
        
        float arrival_time = random_arrival_time();
        
        customer->id = i + 1;
        customer->arrival_time = arrival_time;
        customer->departure_time = 0.0; 
        
        struct EventNode *arrival_event = (struct EventNode *)malloc(sizeof(struct EventNode));
        if (arrival_event == NULL) { exit(1); }
        arrival_event->type = Event_Customer_Arrival;
        arrival_event->time = customer->arrival_time;
        arrival_event->data_id = i; 
        insert_event(&event_queue, arrival_event);
    }

    struct CustomerQueue *current_waiting_queues = (scenario == 1) ? &single_queue : Multiple_Queues;

    while (event_queue != NULL) {
        struct EventNode *current_event = delete_event(&event_queue);
        
        if (current_event->time > G_SIMTIME) {
            free(current_event);
            break;
        }

        sim_clock = current_event->time;

        if (current_event->type == Event_Customer_Arrival) {
            struct Customer *customer = &all_customers[current_event->data_id];
            process_arrival(sim_clock, customer, tellers, num_tellers, &event_queue, current_waiting_queues, scenario);
        } else if (current_event->type == Service_end) { 
            struct Teller *teller = &tellers[current_event->data_id];
            Service_Calculation(sim_clock, teller, &event_queue, current_waiting_queues, num_tellers, scenario);
        } else {
             struct Teller *teller = &tellers[current_event->data_id];
             Idle_Calculation(sim_clock, teller, &event_queue, current_waiting_queues, num_tellers, scenario);
        }
        free(current_event);
    }

    Stats(all_customers, num_customers, sim_clock, tellers, num_tellers, scenario);

    float Time_in_bank = 0.0;
    int Service_provided = 0;
    for (int i = 0; i < num_customers; i++) {
        if (all_customers[i].departure_time > 0.0) {
            Time_in_bank += all_customers[i].departure_time - all_customers[i].arrival_time;
            Service_provided++;
        }
    }
    
    if (scenario == 1) {
        cleanup_queues(&single_queue, 1);
    } else {
        cleanup_queues(Multiple_Queues, num_tellers);
    }

    return (Service_provided > 0) ? Time_in_bank / Service_provided : 0.0;
}

int main(int argc, char *argv[]) {  // used to pass parameters in teminal and to keep their track using indices
    struct Customer all_customers[CUSTOMER_LIMIT]; 

    int num_customers = 0;
    int num_tellers = 0;
    float initial_Sim_timeinmin = 0.0;
    float initial_avg_Service_timeinmin = 0.0;
    
    if (argc != 5) {
        printf("Usage: ./qSim <#customers> <#tellers> <simulationTime_min> <averageServiceTime_min>\n");
        return 1;
    }

    num_customers = atoi(argv[1]); // can be used as eval
    num_tellers = atoi(argv[2]);
    initial_Sim_timeinmin = atof(argv[3]); // can be used as eval
    initial_avg_Service_timeinmin = atof(argv[4]);
    
    G_SIMTIME = initial_Sim_timeinmin * 60.0;
    G_AVG_SERVICETIME = initial_avg_Service_timeinmin * 60.0;
    
    if (num_customers <= 0 || num_customers > CUSTOMER_LIMIT || num_tellers <= 0 || num_tellers > TELLER_LIMIT || G_SIMTIME <= 0.0 || G_AVG_SERVICETIME <= 0.0) {
        printf("Error: Invalid input parameters. Check customer/teller limits or time values.\n");
        return 1;
    }

    srand(time(NULL));

    printf("Starting Bank Simulation with %d Customers, %d Tellers.\n", num_customers, num_tellers);
    printf("Simulation Time: %.2f minutes | Average Service Time: %.2f minutes\n", initial_Sim_timeinmin, initial_avg_Service_timeinmin);

    printf("\n=======================================================");
    float avg_time_single = run_simulation(num_customers, num_tellers, 1, all_customers);
    
    printf("\n=======================================================");
    float avg_time_multiple = run_simulation(num_customers, num_tellers, 2, all_customers);

    printf("\n\n=======================================================");
    printf("\n--- FINAL COMPARATIVE ANALYSIS ---\n");
    printf("Single Queue Average Time in Bank: %.2f minutes\n", avg_time_single / 60.0);
    printf("Multiple Queues Average Time in Bank: %.2f minutes\n", avg_time_multiple / 60.0);

    if (avg_time_single < avg_time_multiple) {
        printf("Conclusion: The Single Common Queue system provided a lower average time spent in the bank.\n");
    } else if (avg_time_multiple < avg_time_single) {
        printf("Conclusion: The Separate Queues Per Teller system provided a lower average time spent in the bank.\n");
    } else {
        printf("Conclusion: Both queue systems performed similarly.\n");
    }
    printf("=======================================================\n");

    return 0;
}