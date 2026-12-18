// main.cpp - racunsko jedro, faza 2
// Uporaba: jedro A.bin b.bin mreza.txt [tol] [maxit]
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

#include "jedro.h"

int main(int argc, char* argv[])
{
    if (argc < 4)
    {
        std::cout << "Uporaba: jedro A.bin b.bin mreza.txt [tol] [maxit]" << std::endl;
        return 1;
    }
    double tol = 1e-6;
    int maxit = 2000000;
    if (argc > 4) tol = std::atof(argv[4]);
    if (argc > 5) maxit = std::atoi(argv[5]);

    // branje
    jedro::CSR A;
    std::vector<double> b;
    jedro::Mreza mreza;
    if (!jedro::beriA(argv[1], A)) return 1;
    if (!jedro::beriB(argv[2], b)) return 1;
    if (!jedro::beriMrezo(argv[3], mreza)) return 1;

    if ((int)b.size() != A.n || (int)mreza.x.size() != A.n)
    {
        std::cerr << "Velikosti A, b in mreze se ne ujemajo!" << std::endl;
        return 1;
    }
    std::cout << "N = " << A.n << ", nnz = " << A.vrednosti.size() << std::endl;
    std::cout << "tol = " << tol << ", maxit = " << maxit << std::endl << std::endl;

    // Gauss-Seidel
    std::vector<double> T_gs;
    auto t0 = std::chrono::steady_clock::now();
    int it_gs = jedro::gaussSeidel(A, b, T_gs, tol, maxit);
    auto t1 = std::chrono::steady_clock::now();
    double cas_gs = std::chrono::duration<double>(t1 - t0).count();

    // Jacobi
    std::vector<double> T_jac;
    t0 = std::chrono::steady_clock::now();
    int it_jac = jedro::jacobi(A, b, T_jac, tol, maxit);
    t1 = std::chrono::steady_clock::now();
    double cas_jac = std::chrono::duration<double>(t1 - t0).count();

    if (it_gs < 0)  std::cout << "OPOZORILO: Gauss-Seidel ni konvergiral!" << std::endl;
    if (it_jac < 0) std::cout << "OPOZORILO: Jacobi ni konvergiral!" << std::endl;

    std::cout << "Gauss-Seidel: " << it_gs << " iteracij, " << cas_gs << " s, ostanek "
              << jedro::ostanek(A, T_gs, b) << std::endl;
    std::cout << "Jacobi:       " << it_jac << " iteracij, " << cas_jac << " s, ostanek "
              << jedro::ostanek(A, T_jac, b) << std::endl;

    // primerjava metod in najvecja temperatura
    double razlika = 0.0;
    int imax = 0;
    for (int i = 0; i < A.n; i++)
    {
        razlika = std::max(razlika, std::fabs(T_gs[i] - T_jac[i]));
        if (T_gs[i] > T_gs[imax]) imax = i;
    }
    std::cout << "max|T_GS - T_Jacobi| = " << razlika << std::endl;
    std::cout << "T_max = " << T_gs[imax] << " degC v vozliscu " << imax
              << " (x = " << mreza.x[imax] << ", y = " << mreza.y[imax] << ")" << std::endl;

    // izpis
    jedro::zapisiTxt("rezultat_GS.txt", mreza, T_gs);
    jedro::zapisiTxt("rezultat_Jacobi.txt", mreza, T_jac);
    jedro::zapisiVtk("rezultat.vtk", mreza, T_gs, T_jac);
    std::cout << "Zapisano: rezultat_GS.txt, rezultat_Jacobi.txt, rezultat.vtk" << std::endl;
    return 0;
}
