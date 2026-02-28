**xv6-riscv LLaMA2: Operating System with Native LLM Inference**

This project extends the xv6-RISC-V teaching operating system to run a LLaMA-2 transformer inference engine natively, demonstrating advanced OS concepts and low-level system optimization. All components, including FPU, threading, networking, and math libraries, were implemented from scratch within xv6, enabling a 15M-parameter model to run entirely inside the OS without external dependencies.
________________________________________
**Overview**

Starting from a bare kernel with no floating-point support, standard libraries, threads, or networking, the project implements:
•	FPU support with context switching for floating-point operations
•	Core math libraries for transformer computations
•	Multi-threading and schedulers for parallel execution
•	UDP/IP network stack and custom file transfer for loading model weights
•	Native LLM inference: 15M parameter LLaMA-2 model running entirely inside xv6
________________________________________
**Team & Collaboration**

This project was completed collaboratively by Maryam Binte Shahid, Fatima Ishaq, Khansa Danish, and Shiza Deewan. Contributions included low-level OS extensions, multithreading, FPU support, network stack, and LLM integration.
________________________________________
**System Requirements**

•	OS: xv6 (Unix-style, RISC-V)
•	RAM: 128MB
•	Model: LLaMA2-C (~60MB)
________________________________________
**Results**

•	Fully functional LLaMA2 inference running natively inside xv6
