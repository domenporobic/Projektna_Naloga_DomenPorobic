# Faza 2 - racunsko jedro v C++

Program prebere sistem A T = b iz faze 1 (A.bin, b.bin), ga shrani v obliki CSR
in resi z metodama Gauss-Seidel in Jacobi. Iteracije se ustavijo, ko je
ostanek max|b - A T| manjsi od tolerance (racuna se vsakih 10 iteracij).

## Datoteke
- src/jedro.h, src/jedro.cpp - branje datotek, CSR, Gauss-Seidel, Jacobi, izpis
- src/main.cpp - glavni program, merjenje casa

## Prevajanje
    g++ -std=c++17 -Wall -O3 src\main.cpp src\jedro.cpp -o jedro.exe
    
## Zagon
    .\jedro.exe A.bin b.bin lopatica_mreza.txt
    
Privzeto tol = 1e-6, maxit = 2000000.

Izhod: rezultat_GS.txt, rezultat_Jacobi.txt (ID x y T) in rezultat.vtk za ParaView.
