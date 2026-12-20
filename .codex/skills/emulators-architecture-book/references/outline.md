# The Architecture of EMULATORS

*Designing and Building a C++ Framework for Classic Computer Emulation*

Ignacio Cea Forniés

## Foreword
Why I Started Writing Emulators | From a Single Emulator to a Framework | The Evolution of EMULATORS | What This Book Is About | Who Should Read This Book | How to Read This Book | Source Code and Conventions

Opening essay — The Journey of a Single Byte

## Part I — Understanding the Problem

### Chapter 1. What Is a Computer Emulator?

- 1.1. Emulation, Simulation and Virtualization
- 1.2. The Anatomy of a Classic Computer
- 1.3. Reproducing Hardware with Software
- 1.4. Functional Accuracy
- 1.5. Instruction-Level Accuracy
- 1.6. Cycle-Level Accuracy
- 1.7. The Importance of Hardware Side Effects
- 1.8. The Cost of Accuracy
- 1.9. The Challenges of Computer Emulation

### Chapter 2. Thinking in Hardware

- 2.1. Computers as Networks of Components
- 2.2. Processors and Instructions
- 2.3. Memory and Address Spaces
- 2.4. Buses and Electrical Signals
- 2.5. Clocks and Synchronization
- 2.6. Registers, Latches and State Machines
- 2.7. Interrupts and External Events
- 2.8. Concurrent Hardware in a Sequential Program
- 2.9. Translating Hardware Concepts into C++

### Chapter 3. From an Emulator to an Emulation Framework

- 3.1. Identifying Common Responsibilities
- 3.2. Separating Generic and Machine-Specific Behaviour
- 3.3. Abstraction and Specialization
- 3.4. Composition and Inheritance
- 3.5. Extensibility and Reusability
- 3.6. Performance and Maintainability
- 3.7. Design Decisions and Architectural Trade-offs
- 3.8. The Design Philosophy of EMULATORS

## Part II — The Architecture of the Framework

### Chapter 4. A Bird's-Eye View of EMULATORS

- 4.1. The Overall Architecture
- 4.2. The CORE Library
- 4.3. Processor Families
- 4.4. Hardware Manufacturer Libraries
- 4.5. Computer-Specific Libraries
- 4.6. The Emulation Layer
- 4.7. The Assembler
- 4.8. Consoles and Communication Libraries
- 4.9. Graphical User Interfaces
- 4.10. Projects and Dependencies
- 4.11. Navigating the Source Code

### Chapter 5. Fundamental Data Types

- 5.1. Representing Binary Information
- 5.2. The UByte Class
- 5.3. Working with UBytes
- 5.4. Unsigned Integers and Arithmetic
- 5.5. Representing Addresses
- 5.6. Endianness
- 5.7. Bit Manipulation
- 5.8. Conversions and Representations
- 5.9. Data and Memory Blocks
- 5.10. Abstraction Costs in Critical Execution Paths

### Chapter 6. The Building Blocks of a Computer

- 6.1. The MotherboardElement Abstraction
- 6.2. Identifying Hardware Components
- 6.3. Component Configuration
- 6.4. Initialization and Reset
- 6.5. Component Relationships
- 6.6. Object Ownership and Lifetime
- 6.7. Information and Introspection
- 6.8. Error Handling
- 6.9. Building a Component Hierarchy

### Chapter 7. Communication Between Components

- 7.1. Modelling Hardware Connections
- 7.2. The Observer Pattern
- 7.3. Observers and Notifiers
- 7.4. Events and Event Data
- 7.5. Modelling Buses
- 7.6. Modelling Wires
- 7.7. Pulses and Latches
- 7.8. Direct and Event-Based Communication
- 7.9. Propagation and Execution Order
- 7.10. Avoiding Unnecessary Dependencies

### Chapter 8. The Computer and the Emulator

- 8.1. The Computer Class
- 8.2. The Emulator Class
- 8.3. Responsibility Boundaries
- 8.4. Building a Computer
- 8.5. Connecting Its Components
- 8.6. Initialization
- 8.7. Running the Computer
- 8.8. Stopping and Restarting
- 8.9. Computer Actions
- 8.10. Hooks and Traps
- 8.11. The Complete Application Lifecycle

## Part III — Time and Execution

### Chapter 9. Modelling Time

- 9.1. Real Time and Emulated Time
- 9.2. Clock Frequencies
- 9.3. Clock Cycles and Machine Cycles
- 9.4. The Clock Class
- 9.5. Measuring Time
- 9.6. Controlling Execution Speed
- 9.7. Host Performance Limitations
- 9.8. Maintaining Temporal Consistency

### Chapter 10. The Main Execution Loop

- 10.1. Anatomy of the Execution Loop
- 10.2. The run Method
- 10.3. The runComputerCycle Method
- 10.4. Executing the CPU
- 10.5. Simulating Chips
- 10.6. The runIOCycle Method
- 10.7. Processing External Events
- 10.8. Execution Order and Dependencies
- 10.9. Stopping Conditions
- 10.10. Following a Complete Execution Cycle

### Chapter 11. Synchronization and Hardware Timing

- 11.1. Components Running at Different Frequencies
- 11.2. Synchronizing the CPU and Other Chips
- 11.3. Instruction Boundaries
- 11.4. Bus Ownership
- 11.5. Wait States
- 11.6. Memory Contention
- 11.7. CPU Stalls
- 11.8. Interrupt Sampling
- 11.9. Timing-Sensitive Software
- 11.10. The Consequences of Being One Cycle Late

### Chapter 12. Accuracy and Performance

- 12.1. What Does Cycle Accuracy Mean?
- 12.2. Choosing the Appropriate Simulation Granularity
- 12.3. Immediate and Deferred Operations
- 12.4. Synchronization Strategies
- 12.5. Fast Execution Paths
- 12.6. Avoiding Unnecessary Computation
- 12.7. Measuring Emulation Performance
- 12.8. Recognizing the Limits of the Model

## Part IV — The Memory Subsystem

### Chapter 13. Physical Memory

- 13.1. Memory as Physical Storage
- 13.2. The PhysicalStorage Class
- 13.3. RAM and ROM
- 13.4. Loading Binary Data
- 13.5. Storage Initialization
- 13.6. Reading and Writing Data
- 13.7. Protecting Memory Contents

### Chapter 14. Building an Address Space

- 14.1. Physical Storage Subsets
- 14.2. Mapping Storage into Addresses
- 14.3. Mirrored Memory
- 14.4. Empty and Random Memory Regions
- 14.5. Overlapping Memory Regions
- 14.6. Activating and Deactivating Subsets
- 14.7. The MemoryView Class
- 14.8. The Memory Class
- 14.9. Multiple Views of the Same Physical Memory

### Chapter 15. Memory Access and Side Effects

- 15.1. Reading Memory
- 15.2. Writing Memory
- 15.3. Memory-Mapped Registers
- 15.4. Read and Write Side Effects
- 15.5. Buffered Memory Operations
- 15.6. The SetMemoryCommand Class
- 15.7. Memory Access Tracking
- 15.8. Inspecting Memory Without Disturbing the Machine
- 15.9. Memory Access Performance

### Chapter 16. Dynamic Memory Configurations

- 16.1. Address Decoding
- 16.2. Bank Switching
- 16.3. ROM Selection
- 16.4. I/O Selection
- 16.5. Cartridge Memory
- 16.6. Separate CPU and Video Address Spaces
- 16.7. The Commodore 64 PLA
- 16.8. The ZX Spectrum Memory Map
- 16.9. The MSX Slot Architecture
- 16.10. Comparing Memory Architectures

### Chapter 17. The Stack

- 17.1. Hardware Stacks
- 17.2. Stack Organization
- 17.3. Stack Pointers
- 17.4. Push and Pull Operations
- 17.5. Stack Direction and Boundaries
- 17.6. The 6502 Stack
- 17.7. The Z80 Stack
- 17.8. Subroutines and Interrupts

## Part V — Emulating a Processor

### Chapter 18. The CPU Architecture

- 18.1. The CPU Abstraction
- 18.2. Describing a Processor Architecture
- 18.3. Registers
- 18.4. The Program Counter
- 18.5. The Status Register
- 18.6. The Stack Interface
- 18.7. CPU State
- 18.8. CPU Transactions
- 18.9. Processor Initialization and Reset

### Chapter 19. Modelling Instructions

- 19.1. Anatomy of an Instruction
- 19.2. Opcodes and Operands
- 19.3. Instruction Descriptions
- 19.4. Instruction Parameters
- 19.5. Addressing Modes
- 19.6. Instruction Families
- 19.7. Instruction Registration
- 19.8. Instruction Decoding
- 19.9. Variable-Length Instructions
- 19.10. Undocumented Instructions

### Chapter 20. Executing Instructions

- 20.1. Fetching an Opcode
- 20.2. Decoding an Instruction
- 20.3. Fetching Operands
- 20.4. Executing an Operation
- 20.5. Updating Registers and Flags
- 20.6. Accessing Memory
- 20.7. Calculating Execution Cycles
- 20.8. Conditional Execution Times
- 20.9. Completing an Instruction
- 20.10. Following an Instruction Through the Framework

### Chapter 21. Interrupts and Exceptional Conditions

- 21.1. Hardware Interrupts
- 21.2. The Interrupt Abstraction
- 21.3. Interrupt Requests
- 21.4. Interrupt Priorities
- 21.5. Maskable and Non-Maskable Interrupts
- 21.6. Interrupt Recognition and Sampling
- 21.7. Interrupt Execution
- 21.8. Returning from an Interrupt
- 21.9. Interrupt Timing Problems

### Chapter 22. The MOS 6500 Processor Family

- 22.1. The Architecture of the MOS 6502
- 22.2. The F6500 Library
- 22.3. The C6500 and C6502 Classes
- 22.4. Addressing Modes
- 22.5. Arithmetic and Processor Flags
- 22.6. Read-Modify-Write Instructions
- 22.7. Page Boundary Crossings
- 22.8. IRQ and NMI
- 22.9. The MOS 6510 and Its I/O Port
- 22.10. Extending an Existing Processor

### Chapter 23. The Zilog Z80 Processor

- 23.1. The Z80 Architecture
- 23.2. The FZ80 Library
- 23.3. Register Banks
- 23.4. Instruction Prefixes
- 23.5. Machine Cycles and T-States
- 23.6. Modelling Machine Cycles with MCycle
- 23.7. Memory and I/O Transactions
- 23.8. Interrupt Modes
- 23.9. Refresh Cycles
- 23.10. Comparing the Z80 and the 6502 Implementations

### Chapter 24. Implementing a New CPU

- 24.1. Defining the Architecture
- 24.2. Implementing Registers
- 24.3. Defining the Instruction Set
- 24.4. Implementing Addressing Modes
- 24.5. Implementing Execution Timing
- 24.6. Supporting Interrupts
- 24.7. Integrating the Processor
- 24.8. Testing the Implementation

## Part VI — Emulating Hardware Chips

### Chapter 25. The Chip Abstraction

- 25.1. The Chip Class
- 25.2. Chip Identification
- 25.3. Internal State
- 25.4. Chip Registers
- 25.5. Connecting a Chip to Memory
- 25.6. Connecting a Chip to Other Components
- 25.7. The simulate Method
- 25.8. Initialization and Reset
- 25.9. Reusable Hardware Implementations

### Chapter 26. Registers and Hardware Behaviour

- 26.1. Registers as Hardware Interfaces
- 26.2. Read-Only and Write-Only Registers
- 26.3. Shared Register Addresses
- 26.4. Individual Bits and Bit Fields
- 26.5. Register Side Effects
- 26.6. Latched Values
- 26.7. Delayed Effects
- 26.8. Internal and Externally Visible State

### Chapter 27. Timers, Counters and I/O Controllers

- 27.1. Modelling Hardware Timers
- 27.2. Counters and Prescalers
- 27.3. Underflow and Reload Behaviour
- 27.4. Input and Output Ports
- 27.5. Data Direction Registers
- 27.6. Interrupt Generation
- 27.7. The MOS CIA
- 27.8. The MOS VIA
- 27.9. Sharing Hardware Across Computers

### Chapter 28. Building a Hardware State Machine

- 28.1. Identifying Hardware States
- 28.2. State Transitions
- 28.3. Inputs and Outputs
- 28.4. Clock-Dependent Behaviour
- 28.5. Intermediate States
- 28.6. Simultaneous Events
- 28.7. Implementing State Machines in C++
- 28.8. Testing State Transitions

## Part VII — Video and Sound

### Chapter 29. The Graphics Architecture

- 29.1. How Classic Computers Generate Video
- 29.2. The GraphicalChip Abstraction
- 29.3. Raster Coordinates
- 29.4. The Raster Class
- 29.5. Visible and Invisible Areas
- 29.6. Screen Memory
- 29.7. Colour Representation
- 29.8. Frame Generation
- 29.9. Displaying the Result

### Chapter 30. Raster-Based Video Emulation

- 30.1. Horizontal and Vertical Timing
- 30.2. Display Windows
- 30.3. Borders and Blanking
- 30.4. Character and Bitmap Modes
- 30.5. Video Memory Fetches
- 30.6. Pixel Generation
- 30.7. Scrolling
- 30.8. Sprites
- 30.9. Priority and Collision Detection
- 30.10. Raster Interrupts
- 30.11. Mid-Frame Register Changes

### Chapter 31. The Commodore VIC-II — An Architectural Case Study

- 31.1. The Internal Architecture of the VIC-II
- 31.2. Registers and Internal State
- 31.3. Raster Timing
- 31.4. Video Counters
- 31.5. Bad Lines
- 31.6. Character and Graphics Fetches
- 31.7. Border Logic
- 31.8. Sprite DMA
- 31.9. Bus Arbitration
- 31.10. Pixel Output and Latency
- 31.11. Synchronization with the 6510
- 31.12. Lessons Learned from Timing-Sensitive Programs

### Chapter 32. Alternative Video Architectures

- 32.1. The VIC-I
- 32.2. The TED
- 32.3. The ZX Spectrum ULA
- 32.4. Video Generation in the ZX80 and ZX81
- 32.5. The MSX Video Display Processor
- 32.6. Shared Memory and Dedicated Video Memory
- 32.7. Comparing Video Generation Strategies
- 32.8. What Can Be Generalized?

### Chapter 33. The Sound Architecture

- 33.1. Digital Representation of Sound
- 33.2. The SoundChip Abstraction
- 33.3. Sound Waves
- 33.4. Voices and Oscillators
- 33.5. Envelopes
- 33.6. Filters
- 33.7. Mixing
- 33.8. Sampling and Buffering
- 33.9. Sound Memory
- 33.10. External Sound Libraries
- 33.11. Audio Output and Synchronization

### Chapter 34. Emulating Sound Devices

- 34.1. Simple Sound Generators
- 34.2. The ZX Spectrum Beeper
- 34.3. The Programmable Sound Generator
- 34.4. The Commodore SID
- 34.5. The TED Sound System
- 34.6. Software-Generated Sound
- 34.7. Accuracy and Computational Cost

## Part VIII — Input, Output and Peripherals

### Chapter 35. The I/O Architecture

- 35.1. Devices and Peripherals
- 35.2. The IO Abstraction
- 35.3. The IOPeripheral Abstraction
- 35.4. Ports and Connections
- 35.5. Peripheral Builders
- 35.6. Connecting and Disconnecting Peripherals
- 35.7. Simulating External Devices
- 35.8. Host Operating System Integration

### Chapter 36. Human Interface Devices

- 36.1. Keyboard Matrices
- 36.2. Keyboard Scanning
- 36.3. Mapping Host Keys
- 36.4. Joysticks
- 36.5. Input Events
- 36.6. Automated Typing
- 36.7. Character Set Conversion
- 36.8. Machine-Specific Input Behaviour

### Chapter 37. Storage Devices and File Formats

- 37.1. Emulated Storage and Host Files
- 37.2. Binary Memory Blocks
- 37.3. Program Files
- 37.4. Cassette Images
- 37.5. Tape Pulses and Signal Timing
- 37.6. Disk Images
- 37.7. Cartridges
- 37.8. Loading and Saving Data
- 37.9. Hardware Emulation and Accelerated Loading

### Chapter 38. Intelligent Peripherals

- 38.1. A Peripheral as a Computer
- 38.2. Serial Communication
- 38.3. Communication Protocols
- 38.4. The Commodore 1541 Disk Drive
- 38.5. Synchronizing Independent Processors
- 38.6. Printer Emulation
- 38.7. The MPS-801 and MPS-802
- 38.8. From Printer Commands to Printed Pages

## Part IX — Tools, Control and Observability

### Chapter 39. The Command Architecture

- 39.1. Controlling the Emulator
- 39.2. The Command Pattern
- 39.3. Command Builders
- 39.4. Command Execution
- 39.5. Standard Commands
- 39.6. Machine-Specific Commands
- 39.7. Extending the Command Set
- 39.8. Implementing a New Command

### Chapter 40. Introspection and Information Formatting

- 40.1. Exposing Internal State
- 40.2. The InfoClass Abstraction
- 40.3. The InfoStructure Class
- 40.4. Hierarchical Information
- 40.5. Formatters
- 40.6. Formatter Builders
- 40.7. Standard and Custom Formats
- 40.8. JSON Representation
- 40.9. Separating Information from Presentation

### Chapter 41. Debugging and Execution Control

- 41.1. Stopping the Machine
- 41.2. Single-Stepping
- 41.3. Breakpoints
- 41.4. Inspecting Registers
- 41.5. Inspecting Memory
- 41.6. Following the Stack
- 41.7. Computer Actions
- 41.8. Hooks and Traps
- 41.9. Debugging Without Changing Emulated Behaviour

### Chapter 42. Execution Tracing and Deep Debugging

- 42.1. Why Conventional Debugging Is Not Enough
- 42.2. The Debug File Architecture
- 42.3. Logging Channels
- 42.4. CPU Execution Traces
- 42.5. Memory Access Traces
- 42.6. Chip-Specific Traces
- 42.7. Correlating Events Across Components
- 42.8. Reconstructing Hardware Behaviour
- 42.9. Finding the First Divergence
- 42.10. Managing Large Execution Traces

### Chapter 43. The Integrated Assembler

- 43.1. Why Include an Assembler?
- 43.2. Assembly Language and Processor Definitions
- 43.3. Grammar
- 43.4. Parsing Source Code
- 43.5. Expressions and Operations
- 43.6. Symbols and Labels
- 43.7. Compilation
- 43.8. Bytecode Generation
- 43.9. Error Reporting
- 43.10. Loading Assembled Programs into Memory

### Chapter 44. Consoles and Remote Communication

- 44.1. The Console Architecture
- 44.2. Local Consoles
- 44.3. Remote Consoles
- 44.4. The Communication Layer
- 44.5. Sending Commands
- 44.6. Receiving Results
- 44.7. Remote Inspection and Control
- 44.8. Sharing Commands Across Interfaces

### Chapter 45. Graphical Front Ends

- 45.1. Separating Emulation from Presentation
- 45.2. SDL Integration
- 45.3. Window and Event Management
- 45.4. The Qt Console Architecture
- 45.5. Visualizing Computer State
- 45.6. Synchronizing the User Interface
- 45.7. Supporting Multiple Machines
- 45.8. Building a New Front End

## Part X — Putting Everything Together

### Chapter 46. Anatomy of the Commodore 64 Emulator

- 46.1. Hardware Overview
- 46.2. Class Structure
- 46.3. Building the Motherboard
- 46.4. The 6510 and Its Processor Port
- 46.5. Memory and the PLA
- 46.6. The VIC-II
- 46.7. The CIAs
- 46.8. The SID
- 46.9. Expansion and Peripheral Ports
- 46.10. From Power-On to BASIC

### Chapter 47. Anatomy of the ZX Spectrum Emulator

- 47.1. Hardware Overview
- 47.2. Class Structure
- 47.3. The Z80
- 47.4. Memory Organization
- 47.5. The ULA
- 47.6. Memory Contention
- 47.7. Keyboard and I/O
- 47.8. Tape Loading
- 47.9. From Reset to the BASIC Interpreter

### Chapter 48. Anatomy of the MSX Emulator

- 48.1. Hardware Overview
- 48.2. Class Structure
- 48.3. The Slot System
- 48.4. The Z80
- 48.5. The Video Display Processor
- 48.6. The Programmable Peripheral Interface
- 48.7. The Programmable Sound Generator
- 48.8. Cartridges
- 48.9. From Reset to MSX BASIC

### Chapter 49. Reusing and Specializing Hardware

- 49.1. Common Commodore Components
- 49.2. From the VIC-20 to the Commodore 64
- 49.3. The Commodore 264 Family
- 49.4. Common Sinclair Components
- 49.5. The ZX80 and ZX81
- 49.6. Sharing Components Across Manufacturers
- 49.7. Supporting Different Computer Models
- 49.8. The Limits of Reusability

### Chapter 50. Building a New Computer from Scratch

- 50.1. Defining the Target Hardware
- 50.2. Choosing a Processor
- 50.3. Designing the Memory Map
- 50.4. Implementing ROM and RAM
- 50.5. Building a Simple Video Controller
- 50.6. Implementing a Keyboard
- 50.7. Connecting the Components
- 50.8. Implementing the Computer Class
- 50.9. Implementing the Emulator Class
- 50.10. Adding Commands and Formatters
- 50.11. Running the First Program
- 50.12. Testing and Extending the Machine

## Part XI — Engineering an Accurate Emulator

### Chapter 51. Testing an Emulator

- 51.1. Defining Correct Behaviour
- 51.2. Unit Testing Fundamental Components
- 51.3. Testing Individual Instructions
- 51.4. Processor Test Suites
- 51.5. Testing Hardware Registers
- 51.6. Testing Timing Behaviour
- 51.7. Integration Tests
- 51.8. System Tests
- 51.9. ROM-Based Tests
- 51.10. Regression Testing
- 51.11. Testing Real Programs

### Chapter 52. Investigating Emulation Errors

- 52.1. From a Visible Symptom to Its Root Cause
- 52.2. Establishing a Reproducible Scenario
- 52.3. Reading Hardware Documentation
- 52.4. Comparing Against Reference Behaviour
- 52.5. Designing Diagnostic Programs
- 52.6. Analysing Execution Traces
- 52.7. Isolating the First Incorrect Cycle
- 52.8. Avoiding Machine-Specific Workarounds
- 52.9. Verifying a Correction
- 52.10. Documenting What We Have Learned

### Chapter 53. Lessons from Real Debugging Sessions

- 53.1. When a Sprite Appears Too Early
- 53.2. When a Border Changes Too Late
- 53.3. When an Interrupt Is Recognized at the Wrong Time
- 53.4. When a Memory Read Changes the Machine
- 53.5. When a Video Counter Is Updated Too Soon
- 53.6. When the CPU and the Video Chip Disagree
- 53.7. When a Program Works by Accident
- 53.8. What These Problems Teach Us About Architecture

### Chapter 54. Performance Engineering

- 54.1. Identifying Critical Execution Paths
- 54.2. Measuring Before Optimizing
- 54.3. Memory Access Optimization
- 54.4. Instruction Dispatch
- 54.5. Reducing Dynamic Allocations
- 54.6. The Cost of Virtual Functions
- 54.7. Optimizing Video Generation
- 54.8. Debugging and Logging Overhead
- 54.9. Preserving Correctness During Optimization

### Chapter 55. Maintaining and Evolving the Framework

- 55.1. Managing Architectural Complexity
- 55.2. Recognizing Abstractions That No Longer Fit
- 55.3. Refactoring Without Breaking Existing Machines
- 55.4. Maintaining Compatibility
- 55.5. Documenting Architectural Decisions
- 55.6. Supporting New Hardware
- 55.7. Known Limitations
- 55.8. Possible Future Directions

## Epilogue — What Building an Emulator Teaches Us About Computers

## Appendices

- Appendix A. Setting Up the Development Environment
- Appendix B. Source Code and Project Organization
- Appendix C. C++ Coding Conventions Used in EMULATORS
- Appendix D. UML Notation Used Throughout This Book
- Appendix E. Binary Arithmetic and Bit Manipulation
- Appendix F. Fundamental Classes Reference
- Appendix G. Processor Instruction Implementation Reference
- Appendix H. Hardware Component Implementation Checklist
- Appendix I. Memory Map Examples
- Appendix J. Hardware Timing Reference
- Appendix K. Debug Trace Examples
- Appendix L. Creating a New Computer — A Developer's Checklist
- Appendix M. Glossary of Emulation and Hardware Terms
- Appendix N. Bibliography and Technical References

## Back matter

- List of Figures
- List of Equations
- List of Tables
- List of Code Listings
- Index
