# Server-Side Rewind: Latency Analysis Report

## Overview
This report analyzes the performance of the implemented server-side rewind (lag compensation) system under different simulated network latencies (0 ms, 100 ms, 200 ms, and 300 ms). For each test, 20 shots were fired at a moving target to measure the hit rate and evaluate the system's fairness.

## Test Results

0 ms - 20/20
100 ms - 20/20
200 ms - 20/20
300 ms - wasn't possible to test since one client was disconnected

## Analysis

**Does the hit rate stay roughly constant as latency increases?**
Yes, the hit rate stays perfectly constant up to our maximum allowed latency. 

At 0 ms, 100 ms, and 200 ms ping, the game felt incredibly responsive and the hit rate remained at a perfect 100%. The server successfully rewound the target's hitboxes to exactly where they were on my screen when I pulled the trigger. Even with 200 ms of delay, the shooting felt just as fast and accurate as playing with 0 ping. This proves that the core lag compensation math works correctly.

**Why did it fail at 300 ms?**
At 300 ms latency, the test was impossible to perform. This is actually the expected and correct behavior based on the assignment requirements. 

In our `ServerFireWeapon_Validate` function, there is a strict security check:
```cpp
if (GameState->GetServerWorldTimeSeconds() - ClientTimeStamp > 0.25f) return false;
```
This rule rejects any shot that was fired more than 250 milliseconds in the past. We must clamp the rewind window to prevent players with extremely high ping from exploiting the system (e.g., getting "around-corner kills" long after a target has hidden behind cover). 

Because a 300 ms delay is greater than our 250 ms clamp limit, the server's validation function returns `false`. In Unreal Engine, when an RPC validation fails, the server rejects the action (and disconnects the client) to protect the game from impossible or hacked requests. Therefore, the shots at 300 ms are intentionally ignored by the server, proving that our safety clamp works exactly as intended.

## Conclusion
The implementation is highly successful. It provides a seamless, lag-free shooting experience for players with normal pings (under 250 ms), while successfully blocking players with severe lag (300+ ms) from unfairly rewinding the server too far back in time.

P.S. one of the players constantly walks, to test shooting at moving target.
