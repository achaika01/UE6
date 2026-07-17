## 1. RPC Spamming & Server Flooding
**Vulnerability:** The server previously trusted the frequency of client RPCs. A malicious client could send hundreds of `Server_RequestAttack` or `Server_RequestInteract` calls per second, potentially crashing the server or gaining an unfair gameplay advantage (e.g., bypassing cooldowns).
**Attack Scenario:** A cheater uses a macro or modified client to spam the attack button, resulting in infinite attacks being processed simultaneously.
**Server-Side Mitigation:** Implemented a reusable `URateLimiterComponent` based on a token-bucket algorithm. It tracks calls per-player and per-action (e.g., "Attack" has a burst allowance of 5 and refills at 3/sec).
**Why Client-Side is Insufficient:** If rate-limiting is only on the client, a modified client simply ignores the cooldown timer and directly sends the RPC to the server. The server must be the ultimate gatekeeper of action frequency.

## 2. Impossible Movement (Speedhacking)
**Vulnerability:** The server accepted location updates from the client without verifying if the movement delta was physically possible within the elapsed time.
**Attack Scenario:** A player manipulates their local memory to multiply their character's velocity by 10, allowing them to traverse the map instantly, or sends artificial coordinate updates to teleport behind enemies.
**Server-Side Mitigation:** Added authoritative movement validation in the `Tick` function of `ACombatCharacter`. The server calculates `DistanceMoved` and compares it against `GetMaxSpeed() * DeltaTime * SafetyMargin`. If exceeded, the server corrects the player by snapping them back to `LastServerLocation`. Legitimate teleports and respawns are safely ignored via `bJustTeleported`.
**Why Client-Side is Insufficient:** The client's memory dictates its local speed. If a cheater modifies their local `MaxWalkSpeed`, the client thinks the movement is valid. Only the server has the untampered elapsed time and authoritative speed values.

## 3. Invalid State Transitions (Actions while Dead)
**Vulnerability:** Gameplay RPCs (`Server_RequestAttack` and `Server_RequestInteract`) lacked state validation. A dead player could still trigger server-side combat logic.
**Attack Scenario:** A player is killed and goes into a ragdoll state. Their client is modified to bypass input-blocking, allowing them to continue shooting and killing enemies while their body is on the ground.
**Server-Side Mitigation:** Added a strict `if (CurrentHP <= 0.0f) return;` check at the very beginning of the `_Implementation` bodies for all action-based RPCs. The server drops the request before executing any logic.
**Why Client-Side is Insufficient:** Input blocking (e.g., `DisableInput()`) is executed on the client. A cheated client can simply re-enable input or directly invoke the RPC memory address. The server must verify the actor's state independently.

## 4. Impossible Target Claims (Fake Kills)
**Vulnerability:** The simulation feature for adding kills (`Server_AddKill`) did not verify the existence or state of the killer.
**Attack Scenario:** A player who is waiting on the respawn screen (or is currently dead) spams the kill-claim key. The server would blindly grant them a kill and increment the victim's death counter.
**Server-Side Mitigation:** In `Server_AddKill_Implementation`, the server now explicitly checks if the requesting `PlayerController` has a valid possessed pawn, and whether that pawn `IsAlive()`. If not, the kill claim is rejected.
**Why Client-Side is Insufficient:** A hacked client can bypass UI restrictions on the respawn screen and send the packet anyway. The server must verify if the player is physically able to perform a kill.

## 5. Excessive Interaction Distance
**Vulnerability:** Previously, interaction with `CombatActivationVolume` relied on the client sending a target to the server. The server did not verify the distance between the player and the interactable object.
**Attack Scenario:** A cheater extracts the memory ID of a button or health pack located on the other side of the map and sends `Server_RequestInteract` with that ID. They activate triggers instantly without traversing the level.
**Server-Side Mitigation:** Modified the interaction architecture. Instead of accepting an object from the client, `Server_RequestInteract` performs its own `SweepMultiByObjectType` on the server, originating from the server's authoritative character location with a strict 200-unit reach.
**Why Client-Side is Insufficient:** The client's line trace or overlap event can be spoofed to report a hit at 10,000 units. The server must perform its own physical trace to ensure the object is genuinely within arm's reach.