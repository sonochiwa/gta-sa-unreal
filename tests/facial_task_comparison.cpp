#include "FacialTask.h"
#include "OracleFixture.h"
#include <array>
#include <cstdio>
#include <exception>
#include <vector>

namespace {
using Values = std::vector<std::int64_t>;
void Append(Values& out, const Values& values) { out.insert(out.end(), values.begin(), values.end()); }
Values Timer(const sa::FacialChild& c) {
    return {c.timerStart, c.timerInterval, c.timerStarted, c.timerStopped};
}
Values State(const sa::FacialTask& t) {
    return {t.child, t.request, t.requestTime, t.queuedRequest, t.queuedTime,
            t.chews, t.talkingLastFrame, t.stopAll};
}
Values Run(const sa::oracle::Record& r) {
    sa::FacialTask task;
    task.child = 1;
    task.chews = r.At(6) != 0;
    task.talkingLastFrame = r.At(7) != 0;
    task.stopAll = r.At(8) != 0;
    task.SetRequest(r.I32(9), r.I32(10), r.I32(11), r.I32(12));
    std::array<sa::FacialChild, 4> children{};
    for (unsigned i = 1; i < 3; ++i) {
        auto& c = children[i];
        c.taskType = i == 1 ? r.I32(4) : 303;
        c.facialType = r.I32(5) + static_cast<std::int32_t>(i - 1);
        c.duration = -73;
        c.timerStart = 0x10203040;
        c.timerInterval = 0x55667788;
        c.timerStarted = r.At(14) != 0;
        c.timerStopped = r.At(15) != 0;
    }
    Values trace;
    std::int32_t size = 0;
    const auto mask = r.U32(19);
    auto allocate = [&](std::int32_t bytes) {
        size = bytes;
        Append(trace, {1, bytes});
        if (mask & 1) {
            task.requestTime = -313;
            task.queuedTime = -727;
        }
        return r.At(16) == 0;
    };
    sa::FacialTaskServices services;
    services.allocate = [&](bool facial) -> std::uint32_t { return allocate(facial ? 28 : 24) ? 3u : 0u; };
    services.childState = [&](std::uint32_t child) -> sa::FacialChild& { return children.at(child); };
    services.childType = [&](std::uint32_t child) {
        Append(trace, {3, child});
        const auto result = children.at(child).taskType;
        if (mask & 4) task.child = 2;
        return result;
    };
    services.abort = [&](std::uint32_t child, std::uint32_t ped, std::int32_t priority, std::uint32_t event) {
        Append(trace, {2, child, ped, priority, event});
        if (mask & 2) task.child = 2;
        return (r.U32(17) & (priority == 2 ? 2u : 1u)) != 0;
    };
    services.hasAnimation = [&](std::uint32_t, std::int32_t anim) {
        Append(trace, {4, anim});
        return (r.U32(18) & (anim == 12 ? 1u : 2u)) != 0;
    };
    sa::CrtRandom random(r.U32(1));
    const sa::FacialPedInputs ped{11, r.U32(13), r.I32(2) != 54 && r.I32(2) != 55,
                                 r.I32(3) == 0 || r.I32(3) == 1};
    std::uint32_t result = 0;
    std::optional<sa::FacialTask> clone;
    switch (r.I32(0)) {
    case 0: task.Initialise(random); break;
    case 1:
        clone = task.Clone(random, [&] { return allocate(32); });
        result = clone ? 3 : 0;
        break;
    case 2: task.SetRequest(r.I32(9), r.I32(10), r.I32(11), r.I32(12)); break;
    case 3: task.StopAll(services); break;
    case 4: result = task.MakeAbortable(11, r.I32(20), r.At(21) == 0 ? 0u : 12u, services); break;
    case 5: result = task.First(ped, services); break;
    case 6: result = task.Next(ped, services); break;
    case 7: result = task.Control(ped, services); break;
    default: throw std::runtime_error("unknown facial operation");
    }
    Values out{result, random.State()};
    Append(out, State(task));
    Append(out, Timer(children[1]));
    Append(out, Timer(children[2]));
    Values made(7, 0), cloned(6, 0);
    if (size && r.At(16) == 0) {
        if (clone) {
            cloned = {clone->child, clone->request, clone->queuedRequest,
                      clone->chews, clone->talkingLastFrame, clone->stopAll};
        } else {
            const auto& c = children[3];
            made = {c.taskType, c.taskType == 303 ? c.facialType : 0, c.duration};
            Append(made, Timer(c));
        }
    }
    Append(out, made);
    Append(out, cloned);
    out.push_back(static_cast<std::int64_t>(trace.size()));
    Append(out, trace);
    out.push_back(sa::FacialTask::Type());
    return out;
}
}

int main(int argc, char** argv) {
    if (argc != 2) {
        std::fprintf(stderr, "usage: facial_task_comparison <fixture>\n");
        return 2;
    }
    try {
        sa::oracle::Mismatches report("facial_task");
        for (const auto& r : sa::oracle::ReadFixture(argv[1])) {
            if (r.tag != "R") { report.Unknown(r); continue; }
            report.Case();
            const auto actual = Run(r);
            report.Check(r, "output length", static_cast<std::int64_t>(r.values.size() - 22),
                         static_cast<std::int64_t>(actual.size()));
            for (std::size_t i = 0; i < actual.size() && i + 22 < r.values.size(); ++i)
                report.Check(r, ("output " + std::to_string(i)).c_str(), r.At(22 + i), actual[i]);
        }
        return report.Finish();
    } catch (const std::exception& e) {
        std::fprintf(stderr, "facial_task_comparison: %s\n", e.what());
        return 1;
    }
}
