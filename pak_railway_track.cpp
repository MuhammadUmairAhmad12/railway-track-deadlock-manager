// Each train = a real process (fork). Track section = resource. Resource Guard = Banker's algorithm.
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <algorithm>
#include <string>
#include <unistd.h>
#include <sys/wait.h>
using namespace std;

struct Train { string name; char type; int pri; vector<int> route;
               int pos = -1; pid_t pid = 0; bool done = false, warned = false; };
vector<Train> T;      // all trains
vector<int> owner;    // owner[track] = which train holds it (-1 = free)
ofstream logFile;     // log file
int tick = 0;         // simulation time (seconds)

void logMsg(const string &m) {
    string s = "[t=" + to_string(tick) + "s] " + m;
    cout << s << endl;
    logFile << s << endl;
}

// Banker's algorithm: after giving this track, can all trains still finish in some order?
bool isSafe(int i, int nxt) {
    vector<int> o = owner, p;
    for (auto &t : T) p.push_back(t.pos);
    if (p[i] >= 0) o[T[i].route[p[i]]] = -1;      // old track released
    o[nxt] = i; p[i]++;                           // new track given (assumption)
    vector<bool> fin;
    for (auto &t : T) fin.push_back(t.done);
    bool moved = true;
    while (moved) {                               // find a train that can complete its whole route
        moved = false;
        for (size_t j = 0; j < T.size(); j++) {
            if (fin[j]) continue;
            bool ok = true;
            for (size_t k = p[j] + 1; k < T[j].route.size(); k++) {
                int s = T[j].route[k];
                if (o[s] != -1 && o[s] != (int)j) ok = false;   // held by another train
            }
            if (ok) {                             // this train can finish, its tracks become free
                fin[j] = true; moved = true;
                for (auto &x : o) if (x == (int)j) x = -1;
            }
        }
    }
    return all_of(fin.begin(), fin.end(), [](bool b) { return b; });
}

bool loadTrains(const string &file) {             // read the timetable file
    ifstream in(file);
    if (!in) return false;
    T.clear();
    string line;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        stringstream ss(line);
        Train t; ss >> t.name >> t.type;
        int s; while (ss >> s) if (s > 0 && s < 100) t.route.push_back(s);
        t.pri = (t.type == 'E') ? 1 : (t.type == 'M') ? 2 : 3;   // Express > Mail > Local
        if (!t.route.empty()) T.push_back(t);
    }
    return !T.empty();
}

void simulate(const string &file, bool guard) {
    if (!loadTrains(file)) { cout << "Timetable file not found: " << file << endl; return; }
    owner.assign(100, -1); tick = 0;
    logFile.open("railway_log.txt", ios::app);
    logMsg(string("=== Started: Resource Guard ") + (guard ? "ON" : "OFF") + " ===");
    while (true) {
        bool progress = false;                     // did anything happen this second?
        for (auto &t : T)                          // trains that finished their current track
            if (t.pid > 0 && waitpid(t.pid, nullptr, WNOHANG) > 0) { t.pid = 0; progress = true; }
        vector<int> order;                         // trains waiting for a track
        for (size_t i = 0; i < T.size(); i++) if (!T[i].done && T[i].pid == 0) order.push_back(i);
        stable_sort(order.begin(), order.end(), [](int a, int b) { return T[a].pri < T[b].pri; });
        for (int i : order) {                      // give tracks in priority order
            Train &t = T[i];
            if (t.pos + 1 >= (int)t.route.size()) {          // route complete
                owner[t.route[t.pos]] = -1; t.done = true; progress = true;
                logMsg(t.name + " reached destination, track " + to_string(t.route[t.pos]) + " is free");
                continue;
            }
            int nxt = t.route[t.pos + 1];
            if (owner[nxt] != -1) continue;                  // track busy, wait
            if (guard && !isSafe(i, nxt)) {                  // deadlock risk, hold the train back
                if (!t.warned) logMsg(t.name + " HELD BACK: giving track " + to_string(nxt) + " is unsafe (deadlock risk)");
                t.warned = true;
                continue;
            }
            if (t.pos >= 0) owner[t.route[t.pos]] = -1;
            owner[nxt] = i; t.pos++; t.warned = false;
            pid_t pid = fork();
            if (pid == 0) { execlp("sleep", "sleep", "2", nullptr); _exit(1); }   // train running on the track
            t.pid = pid; progress = true;
            logMsg(t.name + " [" + t.type + "] entered track " + to_string(nxt) + " (PID " + to_string(pid) + ")");
        }
        if (all_of(T.begin(), T.end(), [](Train &t) { return t.done; })) {
            logMsg("All trains passed safely"); break;
        }
        if (!progress && none_of(T.begin(), T.end(), [](Train &t) { return t.pid > 0; })) {
            logMsg("DEADLOCK! No train can move forward"); break;
        }
        sleep(1); tick++;
    }
    logFile.close();
}

int main() {
    cout << "=== Smart Shell with Resource Guard (Railway Track Manager) ===\n"
         << "Commands: run [file] [noguard] | log | exit\n";
    string line;
    while (true) {
        cout << "railshell> " << flush;
        if (!getline(cin, line)) break;
        stringstream ss(line);
        string cmd, a;
        ss >> cmd;
        if (cmd == "exit") break;
        else if (cmd == "run") {
            string file = "trains.txt"; bool guard = true;
            while (ss >> a) { if (a == "noguard") guard = false; else file = a; }
            simulate(file, guard);
        } else if (cmd == "log") {
            ifstream f("railway_log.txt"); string l;
            while (getline(f, l)) cout << l << endl;
        } else if (!cmd.empty()) cout << "Commands: run [file] [noguard] | log | exit\n";
    }
    return 0;
}
