#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include "types.h"

using namespace std;

// ============================================================
// MEMBER 1: AVL TREE (stores patients and searches by patient ID)
// ============================================================
class AVLTree
{
private:
    struct Node
    {
        Patient data;
        Node *left;
        Node *right;
        int height;
    };

    Node *root;

    int height(Node *node) const
    {
        if (node == NULL)
            return 0;
        return node->height;
    }

    int maxVal(int a, int b) const
    {
        return (a > b) ? a : b;
    }

    int balance(Node *node) const
    {
        if (node == NULL)
            return 0;
        return height(node->left) - height(node->right);
    }

    Node *rotateRight(Node *y)
    {
        Node *x = y->left;
        Node *temp = x->right;

        x->right = y;
        y->left = temp;

        y->height = 1 + maxVal(height(y->left), height(y->right));
        x->height = 1 + maxVal(height(x->left), height(x->right));
        return x;
    }

    Node *rotateLeft(Node *x)
    {
        Node *y = x->right;
        Node *temp = y->left;

        y->left = x;
        x->right = temp;

        x->height = 1 + maxVal(height(x->left), height(x->right));
        y->height = 1 + maxVal(height(y->left), height(y->right));
        return y;
    }

    Node *insertNode(Node *node, const Patient &p)
    {
        if (node == NULL)
        {
            Node *newNode = new Node;
            newNode->data = p;
            newNode->left = NULL;
            newNode->right = NULL;
            newNode->height = 1;
            return newNode;
        }

        if (p.id < node->data.id)
        {
            node->left = insertNode(node->left, p);
        }
        else if (p.id > node->data.id)
        {
            node->right = insertNode(node->right, p);
        }
        else
        {
            return node; // duplicate ID; public insert checks this first
        }

        node->height = 1 + maxVal(height(node->left), height(node->right));
        int b = balance(node);

        // LL case
        if (b > 1 && p.id < node->left->data.id)
            return rotateRight(node);

        // RR case
        if (b < -1 && p.id > node->right->data.id)
            return rotateLeft(node);

        // LR case
        if (b > 1 && p.id > node->left->data.id)
        {
            node->left = rotateLeft(node->left);
            return rotateRight(node);
        }

        // RL case
        if (b < -1 && p.id < node->right->data.id)
        {
            node->right = rotateRight(node->right);
            return rotateLeft(node);
        }

        return node;
    }

    Patient *findNode(Node *node, int id)
    {
        if (node == NULL)
            return NULL;
        if (id == node->data.id)
            return &node->data;
        if (id < node->data.id)
            return findNode(node->left, id);
        return findNode(node->right, id);
    }

    void destroy(Node *node)
    {
        if (node == NULL)
            return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVLTree() : root(NULL) {}

    Patient *insert(const Patient &p)
    {
        if (find(p.id) != NULL)
            return NULL;
        root = insertNode(root, p);
        return find(p.id);
    }

    Patient *find(int id)
    {
        return findNode(root, id);
    }

    int getHeight() const
    {
        return height(root);
    }

    ~AVLTree()
    {
        destroy(root);
    }
};

// ============================================================
// MEMBER 1: LINKED-LIST EVENT QUEUE
// ============================================================
class EventQueue
{
private:
    struct Node
    {
        Event data;
        Node *next;
    };

    Node *frontNode;
    Node *rearNode;

public:
    EventQueue() : frontNode(NULL), rearNode(NULL) {}

    void enqueue(const Event &ev)
    {
        Node *newNode = new Node;
        newNode->data = ev;
        newNode->next = NULL;

        if (rearNode == NULL)
        {
            frontNode = newNode;
            rearNode = newNode;
        }
        else
        {
            rearNode->next = newNode;
            rearNode = newNode;
        }
    }

    Event front()
    {
        // Call front() only after checking !empty().
        return frontNode->data;
    }

    void dequeue()
    {
        if (frontNode == NULL)
            return;
        Node *temp = frontNode;
        frontNode = frontNode->next;
        if (frontNode == NULL)
            rearNode = NULL;
        delete temp;
    }

    bool empty()
    {
        return frontNode == NULL;
    }

    ~EventQueue()
    {
        while (!empty())
            dequeue();
    }
};

// ============================================================
// MEMBER 1: FILE READING
// Event file format:
// time ARRIVE id severity TYPE duration
// time DETERIORATE id newSeverity
// ============================================================
int kindFromText(const string &text)
{
    if (text == "ARRIVE")
        return ARRIVE;
    if (text == "DETERIORATE")
        return DETERIORATE;
    if (text == "DOCTOR_ON")
        return DOCTOR_ON;
    if (text == "DOCTOR_OFF")
        return DOCTOR_OFF;
    if (text == "ROOM_ON")
        return ROOM_ON;
    if (text == "ROOM_OFF")
        return ROOM_OFF;
    return -1;
}

int typeFromText(const string &text)
{
    if (text == "GENERAL")
        return GENERAL;
    if (text == "CARDIAC")
        return CARDIAC;
    if (text == "TRAUMA")
        return TRAUMA;
    return -1;
}

bool idExists(const int ids[], int count, int id)
{
    for (int i = 0; i < count; i++)
    {
        if (ids[i] == id)
            return true;
    }
    return false;
}

class FileReader
{
public:
    int readEvents(const string &filename, EventQueue &q)
    {
        ifstream file(filename.c_str());
        if (!file.is_open())
        {
            cout << "Could not open " << filename << endl;
            return 0;
        }

        const int MAX_IDS = 5000;
        int usedIds[MAX_IDS];
        int usedCount = 0;
        int count = 0;
        int lastTime = -1;
        int lineNo = 0;

        Event ev;
        string kindText, typeText, extra;

        while (file >> ev.time >> kindText >> ev.id)
        {
            lineNo++;
            string error = "";
            ev.severity = 0;
            ev.type = GENERAL;
            ev.duration = 0;

            int kind = kindFromText(kindText);
            if (kind == -1)
            {
                error = "unknown event kind";
            }
            else if (ev.time < 0 || ev.id <= 0)
            {
                error = "time must be non-negative and ID must be positive";
            }
            else if (ev.time < lastTime)
            {
                error = "events must be in time order";
            }
            else
            {
                ev.kind = (EventKind)kind;

                if (ev.kind == ARRIVE)
                {
                    if (idExists(usedIds, usedCount, ev.id))
                    {
                        error = "duplicate patient ID";
                    }
                    else if (!(file >> ev.severity >> typeText >> ev.duration))
                    {
                        error = "incomplete ARRIVE event";
                    }
                    else
                    {
                        int type = typeFromText(typeText);
                        if (ev.severity < 1 || ev.severity > 5)
                            error = "severity must be from 1 to 5";
                        else if (type == -1)
                            error = "unknown treatment type";
                        else if (ev.duration <= 0)
                            error = "duration must be positive";
                        else
                            ev.type = (Type)type;
                    }
                }
                else if (ev.kind == DETERIORATE)
                {
                    if (!(file >> ev.severity))
                        error = "incomplete DETERIORATE event";
                    else if (ev.severity < 1 || ev.severity > 5)
                        error = "severity must be from 1 to 5";
                }
            }

            getline(file, extra); // discard any remaining text on this line

            if (error.empty())
            {
                q.enqueue(ev);
                lastTime = ev.time;
                count++;
                if (ev.kind == ARRIVE && usedCount < MAX_IDS)
                {
                    usedIds[usedCount] = ev.id;
                    usedCount++;
                }
            }
            else
            {
                cout << "Skipped line " << lineNo << ": " << error << endl;
            }
        }

        file.close();
        cout << count << " events loaded from " << filename << endl;
        return count;
    }

    int readResources(const string &filename, int ids[], int caps[], int maxCount)
    {
        ifstream file(filename.c_str());
        if (!file.is_open())
        {
            cout << "Could not open " << filename << endl;
            return 0;
        }

        int count = 0;
        int id, cap;
        while (count < maxCount && file >> id >> cap)
        {
            if (id <= 0 || cap < 1 || cap > 7)
            {
                cout << "Skipped invalid resource: " << id << " " << cap << endl;
            }
            else
            {
                ids[count] = id;
                caps[count] = cap;
                count++;
            }
        }
        file.close();
        return count;
    }
};

// ============================================================
// MEMBER 2: PRIORITY RULE
// ============================================================
bool higher(const Patient &a, const Patient &b, Strategy s)
{
    // FIFO: earlier arrival first; ID breaks a tie.
    if (s == FIFO)
    {
        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;
        return a.id < b.id;
    }

    // Severity-only: smaller severity number first.
    if (s == SEVERITY_ONLY)
    {
        if (a.severity != b.severity)
            return a.severity < b.severity;
        if (a.arrival != b.arrival)
            return a.arrival < b.arrival;
        return a.id < b.id;
    }

    // Proposed rule: severity 1, then 2, then due time for 3/4/5.
    int tierA = tier(a.severity);
    int tierB = tier(b.severity);

    if (tierA != tierB)
        return tierA < tierB;

    if (tierA == 2 && a.due != b.due)
        return a.due < b.due;

    if (a.arrival != b.arrival)
        return a.arrival < b.arrival;
    return a.id < b.id;
}

// ============================================================
// MEMBER 2: MIN-HEAP FOR PATIENT PRIORITY
// Each treatment type has its own heap.
// ============================================================
class PatientHeap
{
private:
    static const int MAX_PATIENTS = 5000;
    Patient *heap[MAX_PATIENTS];
    int heapSize;
    Strategy strategy;

    void swapPatients(int a, int b)
    {
        Patient *temp = heap[a];
        heap[a] = heap[b];
        heap[b] = temp;
        heap[a]->heapPos = a;
        heap[b]->heapPos = b;
    }

    void moveDown(int pos)
    {
        while (true)
        {
            int left = 2 * pos + 1;
            int right = 2 * pos + 2;
            int best = pos;

            if (left < heapSize && higher(*heap[left], *heap[best], strategy))
                best = left;

            if (right < heapSize && higher(*heap[right], *heap[best], strategy))
                best = right;

            if (best == pos)
                break;
            swapPatients(pos, best);
            pos = best;
        }
    }

public:
    PatientHeap(Strategy s = PROPOSED)
    {
        heapSize = 0;
        strategy = s;
    }

    bool empty()
    {
        return heapSize == 0;
    }

    int size()
    {
        return heapSize;
    }

    void insert(Patient *p)
    {
        if (p == NULL || heapSize >= MAX_PATIENTS)
            return;
        heap[heapSize] = p;
        p->heapPos = heapSize;
        moveUp(heapSize);
        heapSize++;
    }

    Patient *top()
    {
        if (empty())
            return NULL;
        return heap[0];
    }

    // Required by shared types.h function list.
    void moveUp(int pos)
    {
        while (pos > 0)
        {
            int parent = (pos - 1) / 2;
            if (!higher(*heap[pos], *heap[parent], strategy))
                break;
            swapPatients(pos, parent);
            pos = parent;
        }
    }

    // Remove any heap position. This is useful when a patient changes type/status
    // or when the allocator needs to remove a selected patient.
    void removeAt(int pos)
    {
        if (pos < 0 || pos >= heapSize)
            return;

        Patient *removed = heap[pos];
        heapSize--;

        if (pos != heapSize)
        {
            Patient *movedPatient = heap[heapSize];
            heap[pos] = movedPatient;
            movedPatient->heapPos = pos;
            moveUp(pos);
            // Use the moved patient's updated position after moveUp.
            moveDown(movedPatient->heapPos);
        }

        removed->heapPos = -1;
    }

    // Convenience function used by the deterioration handler.
    void update(Patient *p)
    {
        if (p == NULL || p->heapPos < 0 || p->heapPos >= heapSize)
            return;
        int pos = p->heapPos;
        moveUp(pos);
        moveDown(p->heapPos);
    }

    // Remove and return the root. Kept as a convenience for this test program.
    Patient *removeTop()
    {
        if (empty())
            return NULL;
        Patient *result = heap[0];
        removeAt(0);
        return result;
    }
};

// ============================================================
// MEMBER 2: PATIENT CONDITION DETERIORATION
// Only waiting patients are updated. Treatment is not interrupted.
// ============================================================
void patientGetsWorse(Patient *p, int newSeverity, int currentTime,
                      PatientHeap &correctHeap)
{
    if (p == NULL)
        return;
    if (p->status != WAITING)
        return;
    if (newSeverity < 1 || newSeverity > 5)
        return;

    // Smaller severity number means a more serious condition.
    if (newSeverity >= p->severity)
        return;

    p->severity = newSeverity;
    int newDue = currentTime + allowedWait(newSeverity);

    // Never move the due time later; keep whichever due time is earlier.
    if (newDue < p->due)
        p->due = newDue;

    correctHeap.update(p);
}

// ============================================================
// MAIN: TEST MEMBER 1 + MEMBER 2 TOGETHER
// This is not yet the complete hospital simulation: Member 3's
// doctors, rooms, allocation and completion/time loop are not included.
// ============================================================
int main()
{
    EventQueue events;
    FileReader reader;

    int loaded = reader.readEvents("events.txt", events);
    if (loaded == 0)
    {
        cout << "No events were loaded. Put a valid events.txt beside the program.\n";
        return 0;
    }

    AVLTree patientTree;
    PatientHeap heaps[3] = {
        PatientHeap(PROPOSED),
        PatientHeap(PROPOSED),
        PatientHeap(PROPOSED)};

    vector<Patient *> patients;

    while (!events.empty())
    {
        Event ev = events.front();
        events.dequeue();

        if (ev.kind == ARRIVE)
        {
            Patient p;
            p.id = ev.id;
            p.severity = ev.severity;
            p.arrival = ev.time;
            p.due = ev.time + allowedWait(ev.severity);
            p.duration = ev.duration;
            p.type = ev.type;
            p.status = WAITING;
            p.heapPos = -1;

            // Save in AVL first. The returned pointer is shared with the heap.
            Patient *saved = patientTree.insert(p);
            if (saved == NULL)
            {
                cout << "Duplicate patient ID ignored: " << ev.id << endl;
            }
            else
            {
                heaps[(int)saved->type].insert(saved);
                patients.push_back(saved);
                cout << "Patient " << saved->id << " arrived; severity "
                     << saved->severity << ", due " << saved->due << endl;
            }
        }
        else if (ev.kind == DETERIORATE)
        {
            Patient *p = patientTree.find(ev.id);
            if (p == NULL)
            {
                cout << "Deterioration ignored; patient not found: " << ev.id << endl;
            }
            else if (p->status != WAITING)
            {
                cout << "Deterioration ignored; patient is not waiting: " << ev.id << endl;
            }
            else if (ev.severity >= p->severity)
            {
                cout << "Deterioration ignored; new severity is not worse: " << ev.id << endl;
            }
            else
            {
                cout << "Patient " << p->id << " gets worse: severity "
                     << p->severity << " -> " << ev.severity << endl;
                patientGetsWorse(p, ev.severity, ev.time, heaps[(int)p->type]);
            }
        }
        else
        {
            // Doctor/room ON/OFF events are read and queued, but Member 3
            // will process them in the complete simulation.
            cout << "Resource event loaded for Member 3 at time " << ev.time << endl;
        }
    }

    cout << "\n========== WAITING PATIENTS BY TREATMENT TYPE ==========" << endl;
    const char *typeNames[3] = {"GENERAL", "CARDIAC", "TRAUMA"};

    for (int t = 0; t < 3; t++)
    {
        cout << "\n"
             << typeNames[t] << " priority order:" << endl;
        while (!heaps[t].empty())
        {
            Patient *p = heaps[t].removeTop();
            cout << "Patient ID: " << p->id
                 << " | Severity: " << p->severity
                 << " | Arrival: " << p->arrival
                 << " | Due: " << p->due
                 << " | Duration: " << p->duration << endl;
        }
    }

    cout << "\nAVL tree height: " << patientTree.getHeight() << endl;
    cout << "Patients stored in AVL tree: " << patients.size() << endl;
    cout << "\nMember 1 + Member 2 test completed." << endl;
    cout << "Note: doctors, rooms, treatment allocation and completion are Member 3's part.\n";

    return 0;
}
