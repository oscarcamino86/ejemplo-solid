#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <ctime>

// ===============================
// 1. SINGLE RESPONSIBILITY PRINCIPLE
// ===============================
class Libro {
public:
    std::string titulo;
    std::string autor;
    std::string isbn;
    bool disponible;

    Libro(std::string t, std::string a, std::string i)
        : titulo(t), autor(a), isbn(i), disponible(true) {}
};

class Usuario {
public:
    std::string nombre;
    std::string id_usuario;

    Usuario(std::string n, std::string id) : nombre(n), id_usuario(id) {}
};

class Prestamo {
public:
    Libro* libro;
    Usuario* usuario;
    time_t fecha_prestamo;
    time_t fecha_devolucion;
    bool devuelto;

    Prestamo(Libro* l, Usuario* u)
        : libro(l), usuario(u), devuelto(false) {
        fecha_prestamo = time(nullptr);
        fecha_devolucion = fecha_prestamo + 14 * 24 * 60 * 60; // 14 días
    }
};

class CalculadoraMulta {
public:
    virtual double calcular(int diasRetraso) const = 0;
    virtual ~CalculadoraMulta() = default;
};

class MultaEstandar : public CalculadoraMulta {
public:
    double calcular(int diasRetraso) const override {
        return diasRetraso * 10;
    }
};

class MultaEstudiante : public CalculadoraMulta {
public:
    double calcular(int diasRetraso) const override {
        return diasRetraso * 5;
    }
};

class MultaVIP : public CalculadoraMulta {
public:
    double calcular(int) const override {
        return 0;
    }
};

class Notificador {
public:
    virtual bool enviar(const std::string& mensaje, const std::string& destinatario) const = 0;
    virtual ~Notificador() = default;
};

class NotificadorEmail : public Notificador {
public:
    bool enviar(const std::string& mensaje, const std::string& destinatario) const override {
        std::cout << " Email a " << destinatario << ": " << mensaje << std::endl;
        return true;
    }
};

class NotificadorSMS : public Notificador {
public:
    bool enviar(const std::string& mensaje, const std::string& destinatario) const override {
        std::cout << " SMS a " << destinatario << ": " << mensaje << std::endl;
        return true;
    }
};

class GestorPrestamos {
private:
    std::shared_ptr<CalculadoraMulta> calculadoraMulta;
    std::shared_ptr<Notificador> notificador;
    std::vector<Prestamo*> prestamos;

public:
    GestorPrestamos(std::shared_ptr<CalculadoraMulta> multa, std::shared_ptr<Notificador> notif)
        : calculadoraMulta(multa), notificador(notif) {}

    Prestamo* realizarPrestamo(Libro* libro, Usuario* usuario) {
        if (!libro->disponible) {
            std::cout << " El libro '" << libro->titulo << "' no esta disponible\n";
            return nullptr;
        }

        libro->disponible = false;
        Prestamo* prestamo = new Prestamo(libro, usuario);
        prestamos.push_back(prestamo);

        char buffer[80];
        strftime(buffer, 80, "%Y-%m-%d", localtime(&prestamo->fecha_devolucion));
        std::string mensaje = "Has prestado '" + libro->titulo + "'. Fecha de devolucion: " + buffer;
        notificador->enviar(mensaje, usuario->nombre);

        std::cout << " Prestamo realizado: '" << libro->titulo << "' para " << usuario->nombre << "\n";
        return prestamo;
    }

    void devolverLibro(Prestamo* prestamo) {
        if (prestamo->devuelto) {
            std::cout << " Este libro ya fue devuelto\n";
            return;
        }

        time_t ahora = time(nullptr);
        if (ahora > prestamo->fecha_devolucion) {
            int diasRetraso = (int)((ahora - prestamo->fecha_devolucion) / (60 * 60 * 24));
            double multa = calculadoraMulta->calcular(diasRetraso);
            std::cout << " Retraso de " << diasRetraso << " dias. Multa: $" << multa << "\n";
        } else {
            std::cout << " Libro devuelto a tiempo\n";
        }

        prestamo->devuelto = true;
        prestamo->libro->disponible = true;
        std::cout << " '" << prestamo->libro->titulo << "' devuelto por " << prestamo->usuario->nombre << "\n";
    }
};

int main() {
    std::cout << "  SISTEMA DE BIBLIOTECA - PRINCIPIOS SOLID\n";
    std::cout << "=============================================\n";

    Libro libro1("1984", "George Orwell", "978-0-452-28423-4");
    Libro libro2("Cien anhos de soledad", "Gabriel Garcia Marquez", "978-84-376-0494-7");

    Usuario usuario1("Ana Garcia", "U001");
    Usuario usuario2("Carlos Lopez", "U002");

    std::shared_ptr<GestorPrestamos> gestor_regular = std::make_shared<GestorPrestamos>(
        std::make_shared<MultaEstandar>(),
        std::make_shared<NotificadorEmail>()
    );

    std::shared_ptr<GestorPrestamos> gestor_estudiante = std::make_shared<GestorPrestamos>(
        std::make_shared<MultaEstudiante>(),
        std::make_shared<NotificadorSMS>()
    );

    Prestamo* prestamo1 = gestor_regular->realizarPrestamo(&libro1, &usuario1);
    Prestamo* prestamo2 = gestor_estudiante->realizarPrestamo(&libro2, &usuario2);

    // Simular retraso
    prestamo1->fecha_devolucion = time(nullptr) - 3 * 24 * 60 * 60;

    std::cout << "\n SIMULANDO DEVOLUCION TARDIA:\n";
    gestor_regular->devolverLibro(prestamo1);

    std::cout << "\n DEVOLUCION A TIEMPO:\n";
    gestor_estudiante->devolverLibro(prestamo2);

    return 0;
}
