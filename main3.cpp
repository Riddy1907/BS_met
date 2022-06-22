#include <iostream>
#include <vector>
#include <unistd.h>
#include <cstring>
#include <chrono>
#include <wait.h>
#include <semaphore.h>

using namespace std;
using namespace std::chrono;

vector <string> vec_Befehle;



vector <pair<int, int> >Pid_mit_Zeit;
vector <pair<int, int> >Pid_mit_Zeit_fertig;

sem_t sem_Prozess_ist_fertig;

int anz_Befehle;

void getInput();
void *func_StarterThread(void *tid);
void *func_AusgabeThread(void *tid);

int main() {

    pthread_mutex_init(&mut_vecBefehle, NULL);
    pthread_mutex_init(&mut_Pid_mit_Zeit, NULL);
    sem_init(&sem_Prozess_ist_fertig, 0, 0);

    std::cout << "Bitte eine Zahl eingeben : ";

    cin >> anz_Befehle;

    cout << "Es können " << anz_Befehle << " Befehle eingegeben werden.\n";

    pthread_t StartThreads[anz_Befehle];
    pthread_t AusgabeThread;

    pthread_create(&AusgabeThread, NULL, func_AusgabeThread, NULL);

    //Befehle eingeben lassen
    getInput();
    for(int i = 0;  i < anz_Befehle; i++)
    {
        getInput();
    }

    //Threads Starten
    for(int i = 0; i < anz_Befehle; i++)
    {
        int status = pthread_create(&StartThreads[i], NULL, func_StarterThread, (void*)i);
        if (status != 0) {
            cout << "error creating StarterThread " << i <<  endl;
            exit(-1);
        }
    }


    for(auto t : StartThreads)
    {
        pthread_join(t, NULL);
    }

    for(auto p : Pid_mit_Zeit)
    {
        cout << "Der Prozess " << p.first << " hat " << p.second << " ms gebraucht.\n";
    }
    return 0;
}

void getInput()
{
    string input;

    printf("Meine Shell: ");

    getline(cin,input);

    if(!input.empty()) {
        vec_Befehle.push_back(input);
    }
}

void *func_StarterThread(void *tid)
{

    //Wörter trennen
    string wort1 = "";
    string wort2 = "";
    char c;

    pthread_mutex_lock(&mut_vecBefehle);
    string befehl = vec_Befehle.back();

    for(int i = 0; i < befehl.size(); i++ )
    {
        c = befehl.at(i);
        //Fall tritt ein wenn der Befehl aus zwei Wörtern besteht
        if(c ==' ')
        {
            wort1 = befehl.substr(0, i);
            wort2 = befehl.substr(i+1, befehl.size());
            break;
        }
        else if(c == befehl.back())
        {
            wort1 = befehl;
        }
    }
    if(!wort1.empty())
    {
        vec_Befehle.pop_back();
    }
    pthread_mutex_unlock(&mut_vecBefehle);
    //Nur für Debug
    // cout << "Vom Thread mit der TID : " << tid << " ist das Wort 1 = " << wort1 << " Wort 2 = " << wort2 << "\n";

    //Beginn mit fork()
    char *argv[256];

    argv[0] = new char[wort1.size()];
    argv[1] = new char[wort2.size()];

    char *argument = strdup((char *) wort1.c_str());
    argv[0] = argument;
    argument = strdup((char *) wort2.c_str());
    argv[1] = argument;

    int pid = fork();
    auto start = high_resolution_clock::now();


    if (pid == 0) {
        int err = execvp(wort1.c_str(), argv);

        if (err == -1) {
            printf("could not execute execvp. %s\n", wort1.c_str());
            throw ("bad execvp arguments");
        }
    }
        //in Parent
    else if(pid > 0){

        printf("Created new process with pid : %d and tid : %d\n", pid, tid);
        waitpid(pid, 0, WUNTRACED);
        auto end = high_resolution_clock::now();
        auto t_time = chrono::duration_cast<chrono::milliseconds>(end - start).count();
        pthread_mutex_lock(&mut_Pid_mit_Zeit);
        Pid_mit_Zeit.push_back(make_pair(pid, t_time));
        pthread_mutex_unlock(&mut_Pid_mit_Zeit);
        sem_post(&sem_Prozess_ist_fertig);
    }
    pthread_exit(NULL);
}

void *func_AusgabeThread(void *tid)
{
    sem_wait(&sem_Prozess_ist_fertig);
    pair<int, int> min, max;

    for(int i = 0; i < anz_Befehle; i++) {
        pthread_mutex_lock(&mut_Pid_mit_Zeit);
        cout << "Der Prozess " << Pid_mit_Zeit.back().first << " hat " << Pid_mit_Zeit.back().second << " ms gebraucht.\n";
        Pid_mit_Zeit_fertig.push_back(make_pair(Pid_mit_Zeit.back().first,Pid_mit_Zeit.back().second));
        Pid_mit_Zeit.pop_back();

        for(auto j : Pid_mit_Zeit_fertig)
        {
            if(j == Pid_mit_Zeit_fertig.front()) {

                min = j;
                max = j;
            }
            else
            {
                if(min.second > j.second)
                {
                    min = j;
                }
                if(max.second < j.second)
                {
                    max = j;
                }
            }
            if(j == Pid_mit_Zeit_fertig.back())
            {
                cout << " Am längsten gedauert hat der Prozess mit der PID " << max.first << " mit einer Dauer von " << max.second << " ms.\n";
                cout << " Am kürzesten gedauert hat der Prozess mit der PID " << min.first << " mit einer Dauer von " << min.second << " ms.\n";
            }
        }
        pthread_mutex_unlock(&mut_Pid_mit_Zeit);
        sem_wait(&sem_Prozess_ist_fertig);
    }

    pthread_exit(NULL);
}
