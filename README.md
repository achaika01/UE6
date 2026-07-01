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

