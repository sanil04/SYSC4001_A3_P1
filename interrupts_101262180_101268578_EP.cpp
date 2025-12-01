/**
 * @file interrupts.cpp
 * @author Sasisekhar Govind
 * @brief template main.cpp file for Assignment 3 Part 1 of SYSC4001
 * 
 */

#include<interrupts_101262180_101268578.hpp>

/*
void FCFS(std::vector<PCB> &ready_queue) {
    std::sort( 
                ready_queue.begin(),
                ready_queue.end(),
                []( const PCB &first, const PCB &second ){
                    return (first.arrival_time > second.arrival_time); 
                } 
            );
}
            */

void EP_Scheduler(std::vector<PCB> &ready_queue) {
    std::sort(ready_queue.begin(), ready_queue.end(),
              [](const PCB &a, const PCB &b) {
                  return a.PID < b.PID; 
              });
}

std::tuple<std::string /* add std::string for bonus mark */ > run_simulation(std::vector<PCB> list_processes) {

    std::vector<PCB> ready_queue;   //The ready queue of processes
    std::vector<PCB> wait_queue;    //The wait queue of processes
    std::vector<PCB> job_list = list_processes;      //A list to keep track of all the processes. This is similar
                                    //to the "Process, Arrival time, Burst time" table that you
                                    //see in questions. You don't need to use it, I put it here
                                    //to make the code easier :).

    unsigned int current_time = 0;
    PCB running_process;

    //Initialize an empty running process
    idle_CPU(running_process);

    std::string execution_status;

    //make the output table (the header row)
    execution_status = print_exec_header();

    //Loop while till there are no ready or waiting processes.
    //This is the main reason I have job_list, you don't have to use it.
    while(!all_process_terminated(job_list)) {

        //Inside this loop, there are three things you must do:
        // 1) Populate the ready queue with processes as they arrive
        // 2) Manage the wait queue
        // 3) Schedule processes from the ready queue

        for (auto &p : job_list) {

            if (p.state == NOT_ASSIGNED && p.arrival_time == current_time) {

                if (assign_memory(p)) {

                    p.state = READY;
                    ready_queue.push_back(p);

                    execution_status += print_exec_status(current_time, p.PID, NEW, READY);

                }
            }
        }

        if (running_process.PID == -1 && !ready_queue.empty()) {

            EP_Scheduler(ready_queue); // Sort by Priority
            run_process(running_process, job_list, ready_queue, current_time);

            execution_status += print_exec_status(current_time, running_process.PID, READY, RUNNING);
        }

        current_time++; 


        if (running_process.PID != -1) {

            running_process.remaining_time--;
            running_process.processing_time++; 


            if (running_process.remaining_time == 0) {

                execution_status += print_exec_status(current_time, running_process.PID, RUNNING, TERMINATED);
                terminate_process(running_process, job_list);
                idle_CPU(running_process);
            } 
            else if (running_process.io_freq > 0 && running_process.processing_time % running_process.io_freq == 0) {
                
                execution_status += print_exec_status(current_time, running_process.PID, RUNNING, WAITING);
                running_process.state = WAITING;

                running_process.start_time = current_time;
                wait_queue.push_back(running_process);
                sync_queue(job_list, running_process);
                idle_CPU(running_process);

            }
        }

        auto it = wait_queue.begin();
        while (it != wait_queue.end()) {

            if ((current_time - it->start_time) >= it->io_duration) {

                it->state = READY;
                it->processing_time = 0;

                ready_queue.push_back(*it);
                execution_status += print_exec_status(current_time, it->PID, WAITING, READY);
                sync_queue(job_list, *it);
                it = wait_queue.erase(it);

            } else {
                
                ++it;
            }
        }

    }
    
    //Close the output table
    execution_status += print_exec_footer();

    return std::make_tuple(execution_status);
}


int main(int argc, char** argv) {

    //Get the input file from the user
    if(argc != 2) {
        std::cout << "ERROR!\nExpected 1 argument, received " << argc - 1 << std::endl;
        std::cout << "To run the program, do: ./interrutps <your_input_file.txt>" << std::endl;
        return -1;
    }

    //Open the input file
    auto file_name = argv[1];
    std::ifstream input_file;
    input_file.open(file_name);

    //Ensure that the file actually opens
    if (!input_file.is_open()) {
        std::cerr << "Error: Unable to open file: " << file_name << std::endl;
        return -1;
    }

    //Parse the entire input file and populate a vector of PCBs.
    //To do so, the add_process() helper function is used (see include file).
    std::string line;
    std::vector<PCB> list_process;
    while(std::getline(input_file, line)) {
        auto input_tokens = split_delim(line, ", ");
        auto new_process = add_process(input_tokens);
        list_process.push_back(new_process);
    }
    input_file.close();

    //With the list of processes, run the simulation
    auto [exec] = run_simulation(list_process);

    write_output(exec, "execution.txt");

    return 0;
}