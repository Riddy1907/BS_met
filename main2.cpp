#include <iostream>
#include <fstream>
#include <string>
#include <stdio.h>
#include <unistd.h>
#include <vector>
#include <thread>
#include <pthread.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <sstream>
#include <wait.h>
#include <semaphore.h>
#include <wait.h>

using namespace std;
using namespace std::chrono;

//pthread_mutex_t  mutex_befehle;
pthread_mutex_t mut_vecBefehle;
pthread_mutex_t mut_pId_and_time;

string myAmountOfCmds_as_str;

int myAmountOfCmds;

vector<string>myGivenCmds_as_str;

void *starter(void* args);


//void read_command(char* parameters[], char* myline);

vector <pair<int, int> >pID_and_time;
vector <pair<int, int> >pID_and_time_finished;

sem_t sem_process_finished;

void *starter(void* tid) {
//Wörter trennen
    string wort1 = "";
    string wort2 = "";
    char c;

    pthread_mutex_lock(&mut_vecBefehle);
    string befehl = myGivenCmds_as_str.back();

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
        myGivenCmds_as_str.pop_back();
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
        pthread_mutex_lock(&mut_pId_and_time);
        pID_and_time.push_back(make_pair(pid, t_time));
        pthread_mutex_unlock(&mut_pId_and_time);
        sem_post(&sem_process_finished);
    }
    pthread_exit(NULL);
}



void process(vector<string>myCommands) {

    int status;

    //alle commands im Vektor durchgehen und read_command uebergeben
    for (int i = 0; i < myAmountOfCmds; ++i) {
        //int status = pthread_create(&StartThreads[i], NULL, starter(), (void*)i);
        if (status != 0) {
            cout << "error creating StarterThread " << i <<  endl;
            exit(-1);
        }
    }
}


//Funktion um Befehl zu lesen
/*
void read_command(char* parameters[], char* myline)
{
    //Variablen deklarieren und oder initialisieren
    char befehl[256];
    int i = 0;
    char* tmp;


    //Befehl in Stücke zerlegen und in tmp abspeichern mit " " als Delimiter
    tmp = strtok(myline, " ");

    strcpy(myline, tmp);

    //Überprüfen, dass tmp nicht leer ist
    while(tmp != NULL)
    {
        //Zerlegte Befehlsstücke in den 2D-Pointer parameters abspeichern
        parameters[i] = new char[256];
        //strcpy(parameters[i], tmp);
        parameters[i] = tmp;
        //Nächsten Befehl holen
        tmp = strtok(NULL, " ");

        //Um +1 erhoehen
        i++;
    }

    //Überprüfen, ob das Kommando vorhanden ist (wegen der Null terminierung)
    if(strcmp(parameters[i-1], "&") == 0) //wenn parameters[i-1] '&' ist
    {
        parameters[i-1] = NULL;
        return;
    }
    else
    {
        parameters[i] = NULL;
    }
 Diente nur im alten prak um befehl im hintergrund auszufuhren
    //Überprüfen, ob das Kommando vorhanden ist
    if(strcmp(parameters[i-1], "&") == 0) //wenn parameters[i-1] '&' ist
    {
        parameters[i-1] = NULL;
        return 0;
    }
    else
    {
        parameters[i] = NULL;
    }

    //Keine Parameter gesetzt
    return 1;

}
*/

void *ausgabe(void* tID) {
    sem_wait(&sem_process_finished);
    pair<int, int> min, max;

    for(int i = 0; i < myAmountOfCmds; i++) {
        pthread_mutex_lock(&mut_pId_and_time);
        cout << "Der Prozess " << pID_and_time.back().first << " hat " << pID_and_time.back().second << " ms gebraucht.\n";
        pID_and_time_finished.push_back(make_pair(pID_and_time.back().first,pID_and_time.back().second));
        pID_and_time.pop_back();

        for(auto j : pID_and_time_finished)
        {
            if(j == pID_and_time_finished.front()) {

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
            if(j == pID_and_time_finished.back())
            {
                cout << "Longest process with PID: " << max.first << " //Duration: " << max.second << " ms." << endl;
                cout << "Shortest process with PID " << min.first << " //Duration: " << min.second << " ms." << endl;
            }
        }
        pthread_mutex_unlock(&mut_pId_and_time);
        sem_wait(&sem_process_finished);
    }

    pthread_exit(NULL);
}


//Funktion um alle Befehle einzulesen in unseren globalen vector und returnen
std::vector<string> myInput() {

    //saving our commands from the keyboard input of the user

    string commandTmp;

    //alle Befehle vorerst speichern
    for (int i = 0; i < myAmountOfCmds; i++) {
        std::cout << i+1 << ". Befehl eingeben: ";

        std::getline(std::cin, commandTmp);

        //pushen nun in unseren Vektor den eingelesen Befehl
        //pthread_mutex_lock(&mutex_befehle);
        myGivenCmds_as_str.push_back(commandTmp);
        //pthread_mutex_unlock(&mutex_befehle);

    }
    //TESTAUSGABE FINAL LOESCHEN
    for (int i = 0; i < myGivenCmds_as_str.size(); ++i) {
        std::cout << "ausgabe:" << myGivenCmds_as_str[i] << std::endl;
    }

    return myGivenCmds_as_str;

}


int main() {

    pthread_mutex_init(&mut_vecBefehle, NULL);
    pthread_mutex_init(&mut_pId_and_time, NULL);
    sem_init(&sem_process_finished, 0, 0);

    //lesen die Anzahl Befehle ein als string
    std::cout << "Anzahl Befehle eingeben: ";
    std::getline(std::cin, myAmountOfCmds_as_str);

    //converten unseren string zu integer
    myAmountOfCmds = stoi(myAmountOfCmds_as_str);

    //NOCH NICHT SICHER OB HIERHIN EINFACH
    pthread_t StartThreads[myAmountOfCmds];
    pthread_t AusgabeThread;

    pthread_create(&AusgabeThread, NULL, ausgabe, NULL);

    process(myInput());
//Threads Starten
    for(int i = 0; i < myAmountOfCmds; i++)
    {
        int status = pthread_create(&StartThreads[i], NULL, starter, (void*)i);
        if (status != 0) {
            cout << "error creating StarterThread " << i <<  endl;
            exit(-1);
        }
    }

    for(auto t : StartThreads)
    {
        pthread_join(t, NULL);
    }
    for(auto p : pID_and_time)
    {
        cout << "Der Prozess " << p.first << " hat " << p.second << " ms gebraucht.\n";
    }
    pthread_exit(0);
    return 0;
}
