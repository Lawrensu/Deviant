# Deviant Class Diagrams

Mermaid class diagrams of the game: one overview, one per assessed concept and one for the settings and screens.

Related docs:
- [README](../README.md): The story and gameplay overview
- [Game architecture](game_architecture.md): The classes and concepts these diagrams show

Notation:
- `<|--`: Inherits from
- `*--`: Owns (composition)
- `o--`: Holds a pointer to (aggregation)
- `-->`: Uses
- `..>`: Creates or reads

Naming:
- Nested types are drawn as their own classes, named after the class they sit in
	- `HashTableEntry` is `HashTable::Entry`, `SinglyLinkedListNode` is `SinglyLinkedList::Node`, `SinglyLinkedListIterator` is `SinglyLinkedList::Iterator`
	- `QueueNode` is `Queue::Node`, `PreorderIterator` is `DirectoryTree::PreorderIterator`
- Diagrams list the members that matter for their concept, not every member


---


# Overview

```mermaid
classDiagram
    class Game
    class World
    class DirectoryTree
    class Directory
    class File
    class Fragment
    class Barrier
    class Process {
        <<abstract>>
    }
    class Defender {
        <<abstract>>
    }
    class Player
    class Fable
    class Astra
    class Command {
        <<abstract>>
    }
    class Parser
    class Save
    class Sandbox
    class Settings
    class Renderer
    class AsciiConverter
    class Audio
    class SinglyLinkedList~T~
    class DoublyLinkedList~T~
    class Stack~T~
    class Queue~T~
    class HashTable~V~

    Process <|-- Player
    Process <|-- Defender
    Defender <|-- Fable
    Defender <|-- Astra

    Game *-- World
    Game *-- Player
    Game *-- Fable
    Game *-- Astra
    Game *-- SinglyLinkedList : inventory
    Game *-- Stack : chain
    Game *-- DoublyLinkedList : history and incident log
    Game *-- Queue : turns, messages and sounds

    World *-- DirectoryTree
    World *-- HashTable : combinations
    World *-- SinglyLinkedList : fragments and barriers
    DirectoryTree *-- Directory
    Directory o-- File
    Directory o-- Barrier
    File o-- Fragment

    Parser ..> Command : creates
    Game --> Command : performs
    Game *-- Save
    Game *-- Sandbox
    Save ..> Sandbox : gameFolder
    Renderer --> Game : draws
    Renderer --> AsciiConverter
    Renderer --> Settings : draws
    Settings ..> Sandbox : gameFolder
    Audio --> Game : plays its sounds
    Audio *-- HashTable : sounds and music
    Audio *-- Queue : voices
```


---


# Inheritance and Derived Classes

```mermaid
classDiagram
    class Process {
        <<abstract>>
        +string name
        +Directory* location
        +takeTurn(game)* bool
    }
    class Player {
        +takeTurn(game) bool
    }
    class Defender {
        <<abstract>>
        +catches(player) bool
    }
    class Fable {
        +Fragment* blockedFragment
        -Directory* watching
        +takeTurn(game) bool
    }
    class Astra {
        +double wrongBranchChance
        +int waitTurns
        -mt19937 random
        +takeTurn(game) bool
        -randomNeighbour(from, avoid) Directory#42;
    }

    Process <|-- Player
    Process <|-- Defender
    Defender <|-- Fable
    Defender <|-- Astra
```


# Polymorphism

```mermaid
classDiagram
    class Game {
        +Queue~Process*~ turns
        +update() void
    }
    class Queue~T~
    class Process {
        <<abstract>>
        +takeTurn(game)* bool
    }
    class Player {
        +takeTurn(game) bool
    }
    class Fable {
        +takeTurn(game) bool
    }
    class Astra {
        +takeTurn(game) bool
    }

    Game *-- Queue : turns
    Queue o-- Process : holds Process*
    Process <|-- Player
    Process <|-- Fable
    Process <|-- Astra

    note for Game "update() calls takeTurn on the front of the queue\nwithout knowing which actor it is"
```


# Hash Table

```mermaid
classDiagram
    class HashTable~V~ {
        -HashTableEntry** buckets
        -int bucketCount
        -int count
        +insert(key, value) void
        +find(key) V#42;
        +remove(key) bool
        +clear() void
        +loadFactor() double
        +print() void
        -hash(key) int
        -rehash() void
    }
    class HashTableEntry {
        +string key
        +V value
        +HashTableEntry* next
    }
    class World {
        +HashTable~Barrier*~ combinations
        +SinglyLinkedList~Fragment*~ fragments
        +SinglyLinkedList~Barrier*~ barriers
        +Directory* astraStart
        +int tokenGrant
        +string outsideFileName
        +string outsideFileText
        +buildAct(act) void
        -clear() void
    }
    class Audio {
        -HashTable~Sound~ sounds
        -HashTable~Music~ music
        +takeSounds(game) void
    }
    class SubmitChainCommand {
        +execute(game) void
    }
    class Barrier
    class Stack~T~

    HashTable *-- HashTableEntry : buckets
    HashTableEntry o-- HashTableEntry : next
    World *-- HashTable : combinations
    World ..> HashTable : inserts every combination
    SubmitChainCommand ..> Stack : builds the key from the chain
    SubmitChainCommand --> HashTable : find(key)
    HashTable o-- Barrier : value
    Audio *-- HashTable : file name to sound
```


# Singly Linked List

```mermaid
classDiagram
    class SinglyLinkedList~T~ {
        -SinglyLinkedListNode* head
        -SinglyLinkedListNode* tail
        -int count
        +pushBack(value) void
        +remove(value) bool
        +contains(value) bool
        +size() int
        +begin() SinglyLinkedListIterator
        +end() SinglyLinkedListIterator
    }
    class SinglyLinkedListNode {
        +T value
        +SinglyLinkedListNode* next
    }
    class SinglyLinkedListIterator {
        -SinglyLinkedListNode* current
    }
    class Game {
        +SinglyLinkedList~Fragment*~ inventory
    }
    class World {
        +SinglyLinkedList~Fragment*~ fragments
        +SinglyLinkedList~Barrier*~ barriers
    }
    class OpenFileCommand
    class AddFragmentCommand
    class Renderer
    class Fragment

    SinglyLinkedList *-- SinglyLinkedListNode
    SinglyLinkedListNode o-- SinglyLinkedListNode : next
    SinglyLinkedList ..> SinglyLinkedListIterator : creates
    Game *-- SinglyLinkedList : inventory
    World *-- SinglyLinkedList : owns fragments and barriers
    SinglyLinkedList o-- Fragment
    OpenFileCommand --> SinglyLinkedList : pushBack
    AddFragmentCommand --> SinglyLinkedList : remove
    Renderer ..> SinglyLinkedListIterator : lists the inventory and the log
    Renderer *-- SinglyLinkedList : message log and subtitles
```


# Doubly Linked List

```mermaid
classDiagram
    class DoublyLinkedList~T~ {
        -DoublyLinkedListNode* head
        -DoublyLinkedListNode* tail
        -int count
        +pushBack(value) void
        +popBack() T
        +back() T
        +size() int
        +begin() DoublyLinkedListIterator
        +end() DoublyLinkedListIterator
        +last() DoublyLinkedListIterator
    }
    class DoublyLinkedListNode {
        +T value
        +DoublyLinkedListNode* prev
        +DoublyLinkedListNode* next
    }
    class DoublyLinkedListIterator {
        -DoublyLinkedListNode* current
    }
    class Game {
        +DoublyLinkedList~Command*~ history
        +DoublyLinkedList~string~ incidentLog
        -DoublyLinkedListIterator revealAt
        +perform(command) bool
        +rewind() bool
        -showRevealLine() void
    }
    class Command {
        <<abstract>>
    }
    class Fable

    DoublyLinkedList *-- DoublyLinkedListNode
    DoublyLinkedListNode o-- DoublyLinkedListNode : prev and next
    DoublyLinkedList ..> DoublyLinkedListIterator : creates
    Game *-- DoublyLinkedList : history and incident log
    DoublyLinkedList o-- Command : history
    Fable ..> DoublyLinkedListIterator : reads the history backward
    Game ..> DoublyLinkedListIterator : replays the incident log forward at the reveal

    note for Game "history: the act's commands, rewind pops the tail\nincidentLog: every command name of the run, kept across acts"
```


# Stack

```mermaid
classDiagram
    class Stack~T~ {
        -T items[Capacity]
        -int count
        +push(value) bool
        +pop() T
        +top() T
        +at(index) T
        +isEmpty() bool
        +isFull() bool
        +size() int
    }
    class Game {
        +Stack~Fragment*~ chain
    }
    class AddFragmentCommand
    class RemoveFragmentCommand
    class SubmitChainCommand
    class PreorderIterator {
        -Stack~Directory*~ toVisit
    }
    class Fragment

    Game *-- Stack : chain
    Stack o-- Fragment
    AddFragmentCommand --> Stack : push
    RemoveFragmentCommand --> Stack : pop
    SubmitChainCommand --> Stack : at, bottom to top
    PreorderIterator *-- Stack : toVisit
```


# Queue

```mermaid
classDiagram
    class Queue~T~ {
        -QueueNode* head
        -QueueNode* tail
        -int count
        +enqueue(value) void
        +dequeue() T
        +front() T
        +isEmpty() bool
        +size() int
    }
    class QueueNode {
        +T value
        +QueueNode* next
    }
    class Game {
        +Queue~Process*~ turns
        +Queue~string~ messages
        +Queue~string~ sounds
        +update() void
        +startAct(act) void
        +say(text) void
        +showDirectory() void
        +endingsFound() int
        +endingLabel(ending) string
        +nextStep() string
    }
    class Audio {
        -Queue~string~ voices
        +takeSounds(game) void
        +update() void
    }
    class Process {
        <<abstract>>
    }

    Queue *-- QueueNode
    QueueNode o-- QueueNode : next
    Game *-- Queue : turns, messages and sounds
    Audio *-- Queue : voices
    Audio --> Game : dequeues sounds
    Queue o-- Process

    note for Game "update(): dequeue the front actor, let it take its turn, enqueue it at the back\nAstra joins when Noticed, or from the start of the final battle where she waits 3 turns"
```


# Tree

```mermaid
classDiagram
    class DirectoryTree {
        +Directory* root
        +find(path) Directory#42;
        +nextStepToward(from, to) Directory#42;
        +begin() PreorderIterator
        +end() PreorderIterator
    }
    class Directory {
        +string name
        +Directory* parent
        +Directory* children[MAX_CHILDREN]
        +int childCount
        +File* files[MAX_FILES]
        +int fileCount
        +Barrier* barrier
        +bool locked
        +int unlockCost
        +bool guardedByFable
        +path() string
    }
    class File
    class Barrier
    class Process {
        <<abstract>>
        +Directory* location
    }
    class Astra
    class MoveCommand

    DirectoryTree *-- Directory : root
    Directory "1" o-- "0..*" Directory : children
    Directory o-- File
    Directory o-- Barrier
    Process o-- Directory : location
    Process <|-- Astra
    Astra --> DirectoryTree : nextStepToward
    MoveCommand --> Directory : child or parent
```


# Iterator

```mermaid
classDiagram
    class SinglyLinkedList~T~ {
        +begin() SinglyLinkedListIterator
        +end() SinglyLinkedListIterator
    }
    class DoublyLinkedList~T~ {
        +begin() DoublyLinkedListIterator
        +end() DoublyLinkedListIterator
        +last() DoublyLinkedListIterator
    }
    class DirectoryTree {
        +find(path) Directory#42;
        +begin() PreorderIterator
        +end() PreorderIterator
    }
    class SinglyLinkedListIterator {
        -SinglyLinkedListNode* current
        +operator*() T
        +operator++() SinglyLinkedListIterator
        +operator!=(other) bool
    }
    class DoublyLinkedListIterator {
        -DoublyLinkedListNode* current
        +operator*() T
        +operator++() DoublyLinkedListIterator
        +operator--() DoublyLinkedListIterator
        +operator!=(other) bool
    }
    class PreorderIterator {
        -Stack~Directory*~ toVisit
        +operator*() Directory#42;
        +operator++() PreorderIterator
        +operator!=(other) bool
    }
    class Renderer
    class Fable
    class Game
    class Save
    class World

    SinglyLinkedList ..> SinglyLinkedListIterator : creates
    DoublyLinkedList ..> DoublyLinkedListIterator : creates
    DirectoryTree ..> PreorderIterator : creates
    Renderer --> SinglyLinkedListIterator : inventory and message log
    Game --> DoublyLinkedListIterator : incident log forward at the reveal
    Fable --> DoublyLinkedListIterator : history backward
    DirectoryTree --> PreorderIterator : find, tree search
    Save --> PreorderIterator : the file holding a fragment
    World --> PreorderIterator : Fable guards every final directory
```


# Command

```mermaid
classDiagram
    class Command {
        <<abstract>>
        +execute(game)* void
        +undo(game)* void
        +canUndo() bool
        +name()* string
        +tokenCost()* int
    }
    class MoveCommand {
        -Directory* target
        -Directory* previous
    }
    class OpenFileCommand {
        -File* file
        -Fragment* taken
    }
    class UnlockCommand {
        -Directory* directory
        -File* file
        -int privilegeSpent
    }
    class AddFragmentCommand {
        -Fragment* fragment
        +getFragment() Fragment#42;
    }
    class RemoveFragmentCommand {
        -Fragment* fragment
    }
    class SubmitChainCommand {
        -string key
        -string result
        +canUndo() bool
    }
    class Parser {
        +parse(input, game) Command#42;
    }
    class Game {
        +DoublyLinkedList~Command*~ history
        +string input
        +perform(command) bool
        +rewind() bool
    }

    Command <|-- MoveCommand
    Command <|-- OpenFileCommand
    Command <|-- UnlockCommand
    Command <|-- AddFragmentCommand
    Command <|-- RemoveFragmentCommand
    Command <|-- SubmitChainCommand
    Parser ..> Command : client, creates
    Game --> Command : invoker, execute and undo
    Command --> Game : receiver
    Game *-- DoublyLinkedList : history
```

---


# Settings and Screens

```mermaid
classDiagram
    class Settings {
        +int musicVolume
        +int soundVolume
        +int displayMode
        +load() bool
        +write() bool
        +displayName(mode)$ string
        +displayWidth(mode)$ int
        +displayHeight(mode)$ int
        -path() string
    }
    class Sandbox {
        +gameFolder()$ string
    }
    class Renderer {
        -RenderTexture2D target
        -int logScroll
        -double transitionStart
        -int ambientLevel
        -SinglyLinkedList~string~ subtitles
        +beginFrame() void
        +endFrame() void
        +scrollLog(lines) void
        +startTransition(act) void
        +drawTitle(game, hasSave) void
        +draw(game) void
        +drawSettings(draft, row, changed) void
        +drawPause(game) void
    }
    class Audio {
        -float musicLevel
        -float soundLevel
        +setVolumes(music, sound) void
    }
    class Game
    class main {
        +runWindowGame() void
    }

    Settings ..> Sandbox : gameFolder
    Renderer --> Settings : draws
    Renderer --> Game : draws the game under the pause
    main *-- Settings : load, edit a draft, apply and write
    main --> Renderer : beginFrame, draw, endFrame
    main --> Audio : setVolumes
    main --> Game : unaware of pause and settings
```
