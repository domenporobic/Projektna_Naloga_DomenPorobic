// jedro.cpp - branje datotek, CSR, Gauss-Seidel, Jacobi in izpis rezultatov
#include "jedro.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <sstream>

namespace jedro
{
    // ---------------------------------------------------------------
    // A.bin: int32 nVrstic, int32 nStolpcev, int32 nnz,
    //        int32 I[nnz], int32 J[nnz] (od 0), double V[nnz]
    // ---------------------------------------------------------------
    bool beriA(const std::string& ime, CSR& A)
    {
        std::ifstream f(ime, std::ios::binary);
        if (!f) { std::cerr << "Ne morem odpreti " << ime << std::endl; return false; }

        int32_t nv, ns, nnz;
        f.read(reinterpret_cast<char*>(&nv), sizeof(int32_t));
        f.read(reinterpret_cast<char*>(&ns), sizeof(int32_t));
        f.read(reinterpret_cast<char*>(&nnz), sizeof(int32_t));

        if (!f || nv <= 0 || nv != ns || nnz <= 0)
        {
            std::cerr << ime << ": napacna glava datoteke" << std::endl;
            return false;
        }

        // velikost datoteke mora biti tocno 12 + nnz*(4+4+8) bajtov
        f.seekg(0, std::ios::end);
        long long velikost = f.tellg();
        long long pricakovano = 12 + 16LL * nnz;
        if (velikost != pricakovano)
        {
            std::cerr << ime << ": velikost " << velikost << " B, pricakovano " << pricakovano << " B" << std::endl;
            return false;
        }
        f.seekg(12);

        std::vector<int32_t> I(nnz), J(nnz);
        std::vector<double> V(nnz);
        f.read(reinterpret_cast<char*>(I.data()), nnz * sizeof(int32_t));
        f.read(reinterpret_cast<char*>(J.data()), nnz * sizeof(int32_t));
        f.read(reinterpret_cast<char*>(V.data()), nnz * sizeof(double));

        for (int p = 0; p < nnz; p++)
        {
            if (I[p] < 0 || I[p] >= nv || J[p] < 0 || J[p] >= nv || std::isnan(V[p]))
            {
                std::cerr << ime << ": napacen element " << p << std::endl;
                return false;
            }
        }

        // pretvorba v CSR (MATLAB-ov find vrne elemente po stolpcih,
        // zato jih najprej prestejemo po vrsticah)
        A.n = nv;
        A.zacetek.assign(nv + 1, 0);
        A.stolpci.resize(nnz);
        A.vrednosti.resize(nnz);
        A.diag.assign(nv, 0.0);

        for (int p = 0; p < nnz; p++)
            A.zacetek[I[p] + 1]++;
        for (int i = 0; i < nv; i++)
            A.zacetek[i + 1] += A.zacetek[i];

        std::vector<int> mesto(A.zacetek.begin(), A.zacetek.end() - 1);
        for (int p = 0; p < nnz; p++)
        {
            int q = mesto[I[p]];
            mesto[I[p]]++;
            A.stolpci[q] = J[p];
            A.vrednosti[q] = V[p];
            if (I[p] == J[p]) A.diag[I[p]] = V[p];
        }

        for (int i = 0; i < nv; i++)
        {
            if (A.diag[i] == 0.0)
            {
                std::cerr << "Vozlisce " << i << " nima enacbe (a_ii = 0)" << std::endl;
                return false;
            }
        }
        return true;
    }

    // b.bin: int32 n, double b[n]
    bool beriB(const std::string& ime, std::vector<double>& b)
    {
        std::ifstream f(ime, std::ios::binary);
        if (!f) { std::cerr << "Ne morem odpreti " << ime << std::endl; return false; }

        int32_t n;
        f.read(reinterpret_cast<char*>(&n), sizeof(int32_t));
        if (!f || n <= 0) { std::cerr << ime << ": napacna dolzina" << std::endl; return false; }

        b.resize(n);
        f.read(reinterpret_cast<char*>(b.data()), n * sizeof(double));
        if (!f) { std::cerr << ime << ": datoteka je prekratka" << std::endl; return false; }
        return true;
    }

    // mreza v tekstovnem formatu (tocke, celice); robnih pogojev ne beremo,
    // ker so ze vsebovani v A in b
    bool beriMrezo(const std::string& ime, Mreza& m)
    {
        std::ifstream f(ime);
        if (!f) { std::cerr << "Ne morem odpreti " << ime << std::endl; return false; }

        std::string vrstica;
        while (std::getline(f, vrstica))
        {
            std::replace(vrstica.begin(), vrstica.end(), ';', ' ');
            std::replace(vrstica.begin(), vrstica.end(), ',', ' ');
            std::istringstream ss(vrstica);
            std::string beseda;
            int st;
            if (!(ss >> beseda)) continue;          // prazna vrstica

            if (beseda == "tocke" && ss >> st)
            {
                m.x.resize(st);
                m.y.resize(st);
                for (int k = 0; k < st; k++)
                {
                    std::getline(f, vrstica);
                    std::replace(vrstica.begin(), vrstica.end(), ';', ' ');
                    std::replace(vrstica.begin(), vrstica.end(), ',', ' ');
                    std::istringstream s(vrstica);
                    int id;
                    s >> id;
                    s >> m.x[id] >> m.y[id];
                }
            }
            else if (beseda == "celice" && ss >> st)
            {
                m.celice.resize(st, std::vector<int>(4));
                for (int k = 0; k < st; k++)
                {
                    std::getline(f, vrstica);
                    std::replace(vrstica.begin(), vrstica.end(), ';', ' ');
                    std::replace(vrstica.begin(), vrstica.end(), ',', ' ');
                    std::istringstream s(vrstica);
                    int id;
                    s >> id;
                    s >> m.celice[id][0] >> m.celice[id][1] >> m.celice[id][2] >> m.celice[id][3];
                }
            }
            else if (beseda == "robni")
            {
                break;
            }
        }
        return !m.x.empty();
    }

    // ostanek r = max_i |b_i - (A T)_i|
    double ostanek(const CSR& A, const std::vector<double>& T, const std::vector<double>& b)
    {
        double r = 0.0;
        for (int i = 0; i < A.n; i++)
        {
            double s = b[i];
            for (int p = A.zacetek[i]; p < A.zacetek[i + 1]; p++)
                s -= A.vrednosti[p] * T[A.stolpci[p]];
            r = std::max(r, std::fabs(s));
        }
        return r;
    }

    // Gauss-Seidel (algoritem 1): nova vrednost T_i se uporabi takoj.
    // Vrne stevilo iteracij (ali -1, ce ni konvergiral).
    int gaussSeidel(const CSR& A, const std::vector<double>& b, std::vector<double>& T, double tol, int maxit)
    {
        T.assign(A.n, 0.0);
        for (int it = 1; it <= maxit; it++)
        {
            for (int i = 0; i < A.n; i++)
            {
                double s = b[i];
                for (int p = A.zacetek[i]; p < A.zacetek[i + 1]; p++)
                {
                    int j = A.stolpci[p];
                    if (j != i) s -= A.vrednosti[p] * T[j];
                }
                T[i] = s / A.diag[i];
            }
            if (it % 10 == 0 && ostanek(A, T, b) <= tol) return it;
        }
        return -1;
    }

    // Jacobi: nov priblizek se izracuna samo iz prejsnjega,
    // zato potrebujemo dva vektorja.
    int jacobi(const CSR& A, const std::vector<double>& b, std::vector<double>& T, double tol, int maxit)
    {
        T.assign(A.n, 0.0);
        std::vector<double> Tnov(A.n);
        for (int it = 1; it <= maxit; it++)
        {
            for (int i = 0; i < A.n; i++)
            {
                double s = b[i];
                for (int p = A.zacetek[i]; p < A.zacetek[i + 1]; p++)
                {
                    int j = A.stolpci[p];
                    if (j != i) s -= A.vrednosti[p] * T[j];
                }
                Tnov[i] = s / A.diag[i];
            }
            T.swap(Tnov);
            if (it % 10 == 0 && ostanek(A, T, b) <= tol) return it;
        }
        return -1;
    }

    // ASCII izpis: ID x y T
    void zapisiTxt(const std::string& ime, const Mreza& m, const std::vector<double>& T)
    {
        std::ofstream f(ime);
        f.precision(10);
        f << "ID x y T\n";
        for (size_t i = 0; i < T.size(); i++)
            f << i << " " << m.x[i] << " " << m.y[i] << " " << T[i] << "\n";
    }

    
    void zapisiVtk(const std::string& ime, const Mreza& m,
                   const std::vector<double>& T_gs, const std::vector<double>& T_jac)
    {
        std::ofstream f(ime);
        f.precision(12);
        int N = m.x.size();
        int M = m.celice.size();

        f << "# vtk DataFile Version 3.0\n";
        f << "Temperatura v lopatici\n";
        f << "ASCII\n";
        f << "DATASET UNSTRUCTURED_GRID\n";

        f << "POINTS " << N << " double\n";
        for (int i = 0; i < N; i++)
            f << m.x[i] << " " << m.y[i] << " 0\n";

        f << "CELLS " << M << " " << 5 * M << "\n";
        for (int k = 0; k < M; k++)
            f << "4 " << m.celice[k][0] << " " << m.celice[k][1] << " "
              << m.celice[k][2] << " " << m.celice[k][3] << "\n";

        f << "CELL_TYPES " << M << "\n";
        for (int k = 0; k < M; k++)
            f << "9\n";

        f << "POINT_DATA " << N << "\n";
        f << "SCALARS T_GaussSeidel double 1\nLOOKUP_TABLE default\n";
        for (int i = 0; i < N; i++) f << T_gs[i] << "\n";
        f << "SCALARS T_Jacobi double 1\nLOOKUP_TABLE default\n";
        for (int i = 0; i < N; i++) f << T_jac[i] << "\n";
    }
}
