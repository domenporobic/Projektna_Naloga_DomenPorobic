// jedro.h - deklaracije funkcij racunskega jedra (faza 2)
#ifndef JEDRO_H
#define JEDRO_H

#include <string>
#include <vector>

namespace jedro
{
    // redka matrika v obliki CSR
    struct CSR
    {
        int n = 0;                      // stevilo vrstic
        std::vector<int> zacetek;       // zacetek vrstice i v stolpci/vrednosti (dolzina n+1)
        std::vector<int> stolpci;       // stolpec neniclnega elementa
        std::vector<double> vrednosti;  // vrednost neniclnega elementa
        std::vector<double> diag;       // diagonala a_ii
    };

    // mreza - potrebujemo jo samo za izpis v ParaView
    struct Mreza
    {
        std::vector<double> x, y;
        std::vector<std::vector<int>> celice;  // ID-ji vozlisc (od 0)
    };

    bool beriA(const std::string& ime, CSR& A);
    bool beriB(const std::string& ime, std::vector<double>& b);
    bool beriMrezo(const std::string& ime, Mreza& m);

    double ostanek(const CSR& A, const std::vector<double>& T, const std::vector<double>& b);
    int gaussSeidel(const CSR& A, const std::vector<double>& b, std::vector<double>& T, double tol, int maxit);
    int jacobi(const CSR& A, const std::vector<double>& b, std::vector<double>& T, double tol, int maxit);

    void zapisiTxt(const std::string& ime, const Mreza& m, const std::vector<double>& T);
    void zapisiVtk(const std::string& ime, const Mreza& m,
                   const std::vector<double>& T_gs, const std::vector<double>& T_jac);
}

#endif
