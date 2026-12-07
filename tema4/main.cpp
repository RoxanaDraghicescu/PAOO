#include <iostream>
#include <string>
#include <utility>

// Tot ce tine de banca e pus in namespace-ul Banca.
namespace Banca {

// 1) SUPRAINCARCAREA OPERATORILOR 
// Istoric: lista de sume (tranzactii), tinuta intr-un tablou alocat pe heap.
class Istoric {
    double* sume;
    int nr;
public:
    Istoric() : sume(nullptr), nr(0) {}
    // copy constructor: tablou NOU, copiaza fiecare suma
    Istoric(const Istoric& alt) : sume(new double[alt.nr]), nr(alt.nr) {
        for (int i = 0; i < nr; ++i) 
            sume[i] = alt.sume[i];
    }

    // move constructor
    Istoric(Istoric&& alt) noexcept : sume(alt.sume), nr(alt.nr) {
        alt.sume = nullptr;
        alt.nr = 0;
    }

    ~Istoric() { delete[] sume; }

    // COPY assignment: obiectul din stanga primeste o COPIE a datelor lui alt
    Istoric& operator=(const Istoric& alt) {
        std::cout << " [copy assignment]\n";
        if (this != &alt) {                       // protectie la h = h
            double* nou = new double[alt.nr];     // copiaza intai
            for (int i = 0; i < alt.nr; ++i) 
                nou[i] = alt.sume[i];
            delete[] sume;                        // sterge dupa
            sume = nou;
            nr = alt.nr;
        }
        return *this;
    }

    // MOVE assignment: obiectul din stanga PREIA datele lui alt, alt ramane gol
    Istoric& operator=(Istoric&& alt) noexcept {
        std::cout << " [move assignment]\n";
        if (this != &alt) {
            delete[] sume;                        // elibereaza ce avea
            sume = alt.sume;                      // preia tabloul lui alt
            nr = alt.nr;
            alt.sume = nullptr;                   // alt nu mai detine nimic
            alt.nr = 0;
        }
        return *this;
    }

    // += adauga o tranzactie
    Istoric& operator+=(double suma) {
        double* nou = new double[nr + 1];
        for (int i = 0; i < nr; ++i) 
            nou[i] = sume[i];
        nou[nr] = suma;
        delete[] sume;
        sume = nou;
        ++nr;
        return *this;
    }

    // + lipeste doua istorice si intoarce un obiect NOU (temporar)
    Istoric operator+(const Istoric& alt) const {
        Istoric rez(*this);
        for (int i = 0; i < alt.nr; ++i) 
            rez += alt.sume[i];
        return rez;
    }

    // [] acces la tranzactia i
    double operator[](int i) const { return sume[i]; }

    // << afisare cu cout; e functie friend, pentru ca in stanga e cout, nu un Istoric
    friend std::ostream& operator<<(std::ostream& os, const Istoric& h);
};

std::ostream& operator<<(std::ostream& os, const Istoric& h) {
    os << "[";
    for (int i = 0; i < h.nr; ++i) {
        if (i > 0) os << ", ";   // virgulă înainte de fiecare element, în afară de primul
        os << h.sume[i];
    }
    os << "]";
    return os;
}

} 

// Acelasi namespace poate fi deschis din nou: tot Banca este.
namespace Banca {
// 2) MOSTENIRE, VIRTUAL, PUR VIRTUAL, INTERFETE

// Interfata: doar functii pur virtuale + destructor virtual.
class Afisabil {
public:
    virtual void afiseaza() const = 0;
    virtual ~Afisabil() = default;
};

// Clasa abstracta (are functii pur virtuale) -> nu se pot crea obiecte Cont.
class Cont : public Afisabil {
protected:                          // vizibile in clasele derivate
    std::string titular;
    double sold;
    Istoric istoric;
public:
    Cont(std::string t, double s) : titular(t), sold(s) {}

    Cont& operator+=(double suma) {         // depunere: cont += 200
        sold += suma;
        istoric += suma;
        return *this;
    }

    // virtuala, cu o implementare implicita (o clasa derivata o poate redefini)
    virtual void retrage(double suma) {
        sold -= suma;
        istoric += -suma;
    }

    // pur virtuale: fiecare clasa derivata TREBUIE sa le scrie
    virtual void finalDeLuna() = 0;
    virtual std::string tip() const = 0;

    void afiseaza() const override {
        std::cout << "  " << tip() << " (" << titular << "): sold " << sold << " lei, tranzactii " << istoric << "\n";
    }
};

// Subclasa 1: cont curent -> comision la retragere, taxa lunara
class ContCurent : public Cont {
    double comision;
public:
    ContCurent(std::string t, double s, double c) : Cont(t, s), comision(c) {}

    void retrage(double suma) override {     
        Cont::retrage(suma + comision);      // apeleaza versiunea din baza
    }
    void finalDeLuna() override { sold -= 5; istoric += -5; }   // taxa 
    std::string tip() const override { return "Cont curent"; }
};

// Subclasa 2: cont de economii -> dobanda lunara
class ContEconomii : public Cont {
    double dobanda;   // procent
public:
    ContEconomii(std::string t, double s, double d) : Cont(t, s), dobanda(d) {}

    // NU redefineste retrage() -> foloseste versiunea mostenita din Cont
    void finalDeLuna() override {
        double d = sold * dobanda / 100;
        sold += d;
        istoric += d;
    }
    std::string tip() const override { return "Cont economii"; }
};

} 

// Un al doilea namespace, pentru afisare
namespace Raport {
    void titlu(const std::string& text) {
        std::cout << "\n=== " << text << " ===\n";
    }
}


int main() {
    using namespace Raport;      // namespace intreg: pot scrie direct titlu(...)
    using Banca::Istoric;        // un singur nume: pot scrie Istoric in loc de Banca::Istoric

    titlu("1) Supraincarcarea operatorilor (Istoric)");
    Istoric h1, h2;
    (h1 += 100) += -30;          // += intoarce *this, deci se poate inlantui
    h2 += 200;
    std::cout << "  h1 = " << h1 << ", h2 = " << h2 << ", h1[0] = " << h1[0] << "\n";

    std::cout << " h3 = h1 (se COPIAZA):\n";
    Istoric h3;
    h3 = h1;
    std::cout << "  h3 = " << h3 << ", h1 = " << h1 << " (h1 ramane la fel)\n";

    std::cout << " h3 = h1 + h2 (rezultatul e temporar, deci se MUTA):\n";
    h3 = h1 + h2;
    std::cout << "  h3 = " << h3 << "\n";

    std::cout << " h4 = std::move(h3) (mutare ceruta explicit):\n";
    Istoric h4;
    h4 = std::move(h3);
    std::cout << "  h4 = " << h4 << ", h3 = " << h3 << " (h3 a ramas gol)\n";

    titlu("2) Mostenire si functii virtuale (Cont)");
    // Banca::Cont c("X", 0);    // EROARE: Cont e abstracta
    Banca::ContCurent   cc("Ana", 1000, 2.5);   
    Banca::ContEconomii ce("Mihai", 5000, 3);
    cc += 200;
    ce += 1000;

    // Acelasi cod pentru ambele conturi, prin pointer la clasa de baza.
    // Functia apelata se alege la rulare, dupa tipul REAL al obiectului.
    Banca::Cont* conturi[] = { &cc, &ce };
    for (Banca::Cont* p : conturi) {
        p->retrage(100);         // ContCurent: cu comision; ContEconomii: versiunea din Cont
        p->finalDeLuna();        // ContCurent: taxa -5; ContEconomii: +3% dobanda
        p->afiseaza();
    }

    std::cout << " prin referinta la interfata Afisabil:\n";
    Banca::Afisabil& r = cc;
    r.afiseaza();
    return 0;
}