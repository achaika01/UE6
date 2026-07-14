## Architecture & Responsibilities
(mermaid)
```
graph TD
    subgraph Server Only [Server Authority]
        GM[ATDMGameMode]
        GM -->|Assigns Team| PS[ATDMPlayerState]
        GM -->|Handles Kills/Deaths| PS
        GM -->|Updates Scores & Time| GS[ATDMGameState]
    end

    subgraph Replicated State [Replicated to All Clients]
        GS -->|Replicates Scores & RemainingTime| GS_Client[ATDMGameState - Client]
        PS -->|Replicates TeamId, Kills, Deaths| PS_Client[ATDMPlayerState - Client]
    end

    subgraph Client UI [Local Client UI]
        GS_Client -->|OnRep broadcast| UI[WBP_Scoreboard Widget]
        PS_Client -->|OnRep broadcast| UI
        PC[ATDMPlayerController] -->|Spawns| UI
    end
```

### Class Responsibilities
* **`ATDMGameMode`**: Manages match rules, player spawning, team assignment on login, match timer countdown, and authoritative scoring of kills on the server.
* **`ATDMGameState`**: Holds replicated match-wide state, specifically `TeamScores` and `RemainingMatchTime`. Broadcasts updates via delegate events on clients.
* **`ATDMPlayerState`**: Holds replicated player-specific statistics (`TeamId`, `Kills`, `Deaths`). Broadcasts updates via delegate events on clients.
* **`ATDMPlayerController`**: Spawns the scoreboard UI on the viewport for local players and registers Enhanced Input Mapping Contexts.

---

## Kill-Handling Design Rationale

**Why did we choose to put the kill-handling on the server (`AGameMode`) class?**

In multiplayer game development, security and authority are paramount. Clients cannot be trusted to report gameplay events like hits, kills, or deaths because a malicious client could modify local memory to send fraudulent kill notifications or ignore damage. Therefore, all authoritative game rule enforcement must take place on the server. 

The `AGameMode` class exists **strictly on the server** (calling `GetWorld()->GetAuthGameMode()` on any client returns `nullptr`). By placing `ScoreKill` inside `ATDMGameMode`, we ensure that:
1. Only the server can calculate score increments and increment player kill/death counts.
2. The score state remains secure and is broadcast to clients down through replication (`GameState` and `PlayerState`), making cheating impossible.

---

## Testing & Kill Simulation

To easily test score replication and scoreboard UI updates without full weapon/damage systems:
* **Key Bind (`K`)**: Pressing the `K` key on any client triggers a simulated kill event.
  - The client invokes a Server RPC (`Server_AddKill`) to request a simulated kill.
  - The server authoritatively increments `Kills` for the killer player state and increments `TeamScores` for the killer's team.
  - The server searches the current `PlayerArray` for a player on the **opposing team** (if one exists).
  - If an opposing player is found, the server authoritatively increments their `Deaths` by 1.
  - All modified stats replicate back to all clients, dynamically triggering the multicast delegates to update the event-driven `WBP_Scoreboard` UI.

---

## Multiplayer Backend & Session Management

**Backend Used:** 
I used Steam via the Unreal Engine 5 Online Subsystem Steam.
* **Why Steam?** Steam provides robust NAT punchthrough, global lobby discovery without needing to host a custom dedicated matchmaking server, and automatically handles complex peer-to-peer connection routing. 
* **Implementation:** The session creation, finding, and joining logic was implemented entirely in Blueprints using the Advanced Sessions and Advanced Steam Sessions plugins.

**Authentication Method:** 
I utilized native Steam Authentication. The `OnlineSubsystemSteam` automatically handles authentication behind the scenes. When a player launches the game, they are authenticated via their active Steam Client. When joining a lobby, Steam automatically negotiates auth tickets and securely validates the player's unique Steam ID before allowing the connection.

**Known Limitations:**
1. **Spacewar App ID (480):** Because the project uses the public developer App ID 480, Steam often heavily restricts or region-locks lobby visibility based on the player's Steam Download Region. Players must be in the same download region (or manually change it in their Steam settings) to reliably see each other's sessions.
2. **Listen Server Architecture:** The game uses a Listen Server model where the host acts as both a player and the server. This introduces a "host advantage" (zero latency for the host) and means the match ends instantly if the host disconnects, closes the game, or crashes.
3. **No Cross-play:** The current networking configuration is strictly tied to the Steam ecosystem and does not support Epic Online Services (EOS), LAN fallback (when Steam is active), or console cross-play.
