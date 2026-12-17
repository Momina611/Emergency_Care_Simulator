#ifndef TYPES_H
#define TYPES_H

enum Type { GENERAL, CARDIAC, TRAUMA };
enum Status { WAITING, IN_TREATMENT, DONE };
enum Strategy { PROPOSED, FIFO, SEVERITY_ONLY };
enum State { FREE, BUSY, OFF };
enum EventKind { ARRIVE, DETERIORATE, DOCTOR_ON, DOCTOR_OFF, ROOM_ON, ROOM_OFF };

struct Patient {
    int id, severity, arrival, due, duration;
    Type type;
    Status status;
    int heapPos;
};

struct Resource {
    int id;
    int capabilities;
    State state;
    bool offPending;
    int busyMinutes;
};

struct Event {
    int time;
    EventKind kind;
    int id;
    int severity;
    Type type;
    int duration;
};

struct Assignment { Patient* patient; int doctorId, roomId; };
struct Completion { int time, doctorId, roomId; Patient* patient; };

inline bool canTreat(int capabilities, Type t) {
    return (capabilities & (1 << t)) != 0;
}

inline int allowedWait(int severity) {
    const int limit[] = {0, 5, 15, 30, 60, 120};
    if (severity < 1 || severity > 5) return 120;
    return limit[severity];
}

inline int tier(int severity) {
    return severity == 1 ? 0 : severity == 2 ? 1 : 2;
}

#endif
