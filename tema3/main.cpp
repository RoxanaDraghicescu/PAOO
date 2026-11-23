#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

// ---------------- Items 10 + 11 ----------------
class Playlist {
public:
    Playlist(std::string name) : name_(name), songs_(nullptr), count_(0) {}

    Playlist(const Playlist& rhs)
        : name_(rhs.name_), songs_(new std::string[rhs.count_]), count_(rhs.count_) {
        for (std::size_t i = 0; i < count_; ++i) songs_[i] = rhs.songs_[i];
    }

    ~Playlist() { delete[] songs_; }

    // Item 10: intoarce o referinta la *this
    // Item 11: copy-and-swap. Copia se face inainte sa stergem ceva
    // (Gresit ar fi: delete[] songs_; apoi copiere din rhs -> la p = p am citi memorie deja stearsa.)
    Playlist& operator=(const Playlist& rhs) {
        Playlist temp(rhs);
        std::swap(name_, temp.name_);
        std::swap(songs_, temp.songs_);
        std::swap(count_, temp.count_);
        return *this;
    }

    // Item 10: aceeasi conventie si pentru +=.
    Playlist& operator+=(const std::string& song) {
        std::string* bigger = new std::string[count_ + 1];
        for (std::size_t i = 0; i < count_; ++i) bigger[i] = songs_[i];
        bigger[count_++] = song;
        delete[] songs_;
        songs_ = bigger;
        return *this;
    }

    void print() const {
        std::cout << name_ << ":";
        for (std::size_t i = 0; i < count_; ++i) std::cout << " " << songs_[i];
        std::cout << "\n";
    }

private:
    std::string name_;
    std::string* songs_;
    std::size_t count_;
};

// ---------------- Item 12 ----------------
class Song {
public:
    Song(std::string title) : title_(title) {}
    Song(const Song& rhs) : title_(rhs.title_) {}
    Song& operator=(const Song& rhs) { title_ = rhs.title_; return *this; }
    const std::string& title() const { return title_; }
private:
    std::string title_;
};

// GRESIT: copiaza doar kbps_, uita partea Song (titlul).
class BadHiResSong : public Song {
public:
    BadHiResSong(std::string title, int kbps) : Song(title), kbps_(kbps) {}
    BadHiResSong& operator=(const BadHiResSong& rhs) {
        kbps_ = rhs.kbps_;      // lipseste Song::operator=(rhs)
        return *this;
    }
    int kbps() const { return kbps_; }
private:
    int kbps_;
};

// CORECT: copiaza si partea Song, si membrii proprii.
class HiResSong : public Song {
public:
    HiResSong(std::string title, int kbps) : Song(title), kbps_(kbps) {}

    HiResSong(const HiResSong& rhs) : Song(rhs), kbps_(rhs.kbps_) {}
    HiResSong& operator=(const HiResSong& rhs) {
        Song::operator=(rhs);   // copiaza partea din clasa de baza
        kbps_ = rhs.kbps_;      // si membrii proprii
        return *this;
    }
    int kbps() const { return kbps_; }
private:
    int kbps_;
};

// ---------------- Item 13 ----------------
struct Track {
    std::string title;
    Track(std::string t) : title(t) { std::cout << "  incarc " << title << "\n"; }
    ~Track() { std::cout << "  eliberez " << title << "\n"; }
};

Track* createTrack(std::string title) {   // apelantul trebuie sa faca delete
    return new Track(title);
}

// Manual delete
void playManual() {
    Track* pTrack = createTrack("Bolero");
    // ...                 
    delete pTrack;           // s-ar putea sa nu ruleze niciodata: leak
}

// Un obiect gestioneaza resursa (RAII)
void play() {
    std::unique_ptr<Track> pTrack(createTrack("Bolero"));
    throw std::runtime_error("eroare la redare");
}   // destructorul lui unique_ptr sterge Track-ul, chiar si la exceptie

// ---------------- Item 14 ----------------
struct Device { bool open = false; };
void openDevice(Device* d)  { d->open = true;  std::cout << "  deschis\n"; }
void closeDevice(Device* d) { d->open = false; std::cout << "  inchis\n"; }

// 1) Copierea interzisa: copia implicita ar copia doar pointerul, iar ambele obiecte ar inchide dispozitivul 
class DeviceGuard {
public:
    DeviceGuard(Device* d) : dev_(d) { openDevice(dev_); }
    ~DeviceGuard() { closeDevice(dev_); }
    DeviceGuard(const DeviceGuard&) = delete;
    DeviceGuard& operator=(const DeviceGuard&) = delete;
private:
    Device* dev_;
};

// 2) Numarare de referinte: shared_ptr cu deleter custom; ultima copie inchide.
class SharedDevice {
public:
    SharedDevice(Device* d) : dev_(d, closeDevice) { openDevice(d); }
private:
    std::shared_ptr<Device> dev_;
};
// 3) Copiere profunda: Playlist (fiecare copie are tabloul ei).
// 4) Transfer de proprietate: std::unique_ptr<Device, void(*)(Device*)> (doar std::move).

int main() {
    std::cout << "Items 10-11:\n";
    Playlist a("A"), b("B"), c("C");
    (c += "Song1") += "Song2";
    a = b = c;          // lant de atribuiri
    a = a;              // atribuire catre sine
    std::cout << " dupa a = b = c si a = a, toate au continutul lui c:\n";
    std::cout << "  a = "; a.print();
    std::cout << "  b = "; b.print();

    std::cout << "\nItem 12:\n";
    BadHiResSong b1("Clair de Lune", 2304), b2("Imagine", 1411);
    b2 = b1;
    std::cout << "  gresit: " << b2.title() << ", " << b2.kbps() << " kbps\n";
    HiResSong s1("Clair de Lune", 2304), s2("Imagine", 1411);
    s2 = s1;
    std::cout << "  corect: " << s2.title() << ", " << s2.kbps() << " kbps\n";

    std::cout << "\nItem 13:\n";
    std::cout << " 1) unique_ptr - un singur proprietar:\n";
    {
        auto p1 = std::make_unique<Track>("Solo");
        // auto p2 = p1;          // eroare: unique_ptr nu se copiaza
        auto p3 = std::move(p1);  // p1 devine null, p3 detine Track-ul
        std::cout << "  p1 este " << (p1 ? "plin" : "null") << ", p3 este " << (p3 ? "plin" : "null") << "\n";
    }   // p3 dispare aici -> Track-ul e sters

    std::cout << " 2) shared_ptr - mai multi proprietari:\n";
    {
        auto sp1 = std::make_shared<Track>("Duet");
        {
            auto sp2 = sp1;       // amandoi detin Track-ul
            std::cout << "  proprietari: " << sp1.use_count() << "\n";   // 2
        }   // sp2 dispare, dar Track-ul ramane (mai e sp1)
        std::cout << "  proprietari: " << sp1.use_count() << " (Track-ul inca exista)\n";
    }   // ultimul proprietar dispare -> Track-ul e sters

    std::cout << "\nItem 14:\n";
    Device speakers;
    /*copiere interzisa);
    {
        DeviceGuard g(&speakers);
        DeviceGuard g2(g);   // nu compileaza
    }   // g dispare -> inchis*/

    std::cout << " SharedDevice (2 copii, dar un singur open si un singur close):\n";
    {
        SharedDevice d1(&speakers);
        SharedDevice d2 = d1;
        std::cout << "  doua copii in viata\n";
    }   // ultima copie dispare -> inchis
    return 0;
}