#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <algorithm>
#include <clocale>

using namespace std;


enum Tipo { ATOMO, NO, Y, O, SI_ENTONCES, BICONDICIONAL };

struct Formula {
    Tipo tipo;
    char var = ' ';            // Variable asignada (p, q, r...)
    vector<Formula> sub;       // Subfórmulas
};

map<string, char> diccionarioAtomos;
char siguienteVariable = 'p';



string limpiarTexto(string s) {
    transform(s.begin(), s.end(), s.begin(), ::tolower);
    if (!s.empty() && s.back() == '.') s.pop_back();

    size_t start = s.find_first_not_of(" \t");
    size_t end = s.find_last_not_of(" \t");
    if (start == string::npos) return "";
    return s.substr(start, (end - start + 1));
}

size_t buscarPalabraClave(const string& texto, const vector<string>& claves, string& encontrada) {
    size_t minPos = string::npos;
    for (const auto& clave : claves) {
        size_t pos = texto.find(clave);
        if (pos != string::npos && pos < minPos) {
            minPos = pos;
            encontrada = clave;
        }
    }
    return minPos;
}

Formula parsearEspanol(string texto) {
    texto = limpiarTexto(texto);
    string kwFound;

    // 1. Bicondicional ("si y solo si", "equivale a")
    vector<string> sinonimosIff = { " si y solo si ", " equivale a " };
    size_t posIff = buscarPalabraClave(texto, sinonimosIff, kwFound);
    if (posIff != string::npos) {
        return { BICONDICIONAL, ' ', { parsearEspanol(texto.substr(0, posIff)), parsearEspanol(texto.substr(posIff + kwFound.length())) } };
    }

    // 2. Condicional ("si...", "cuando...", "entonces", "implica que")
    if (texto.rfind("si ", 0) == 0 || texto.rfind("cuando ", 0) == 0) {
        size_t inicioCond = (texto.rfind("si ", 0) == 0) ? 3 : 7;
        vector<string> separadoresEntonces = { " entonces ", ", entonces ", " implica que ", ", " };
        size_t posSep = buscarPalabraClave(texto, separadoresEntonces, kwFound);

        if (posSep != string::npos && posSep > inicioCond) {
            string cond = texto.substr(inicioCond, posSep - inicioCond);
            string cons = texto.substr(posSep + kwFound.length());
            return { SI_ENTONCES, ' ', { parsearEspanol(cond), parsearEspanol(cons) } };
        }
    }

    // 3. Disyunción ("o", "o bien")
    vector<string> sinonimosOr = { " o bien ", " o " };
    size_t posOr = buscarPalabraClave(texto, sinonimosOr, kwFound);
    if (posOr != string::npos) {
        return { O, ' ', { parsearEspanol(texto.substr(0, posOr)), parsearEspanol(texto.substr(posOr + kwFound.length())) } };
    }

    // 4. Conjunción ("y", "además", "también", "pero")
    vector<string> sinonimosAnd = { " y ", " además ", " también ", " pero " };
    size_t posAnd = buscarPalabraClave(texto, sinonimosAnd, kwFound);
    if (posAnd != string::npos) {
        return { Y, ' ', { parsearEspanol(texto.substr(0, posAnd)), parsearEspanol(texto.substr(posAnd + kwFound.length())) } };
    }

    // 5. Negaciones prefijas ("es falso que", "no es verdad que", "no ")
    vector<string> prefijosNo = { "es falso que ", "no es verdad que ", "no " };
    for (const auto& prefijo : prefijosNo) {
        if (texto.rfind(prefijo, 0) == 0) {
            return { NO, ' ', { parsearEspanol(texto.substr(prefijo.length())) } };
        }
    }

    // Negación intercalada ("no voy a trabajar")
    size_t posNoMid = texto.find(" no ");
    if (posNoMid != string::npos) {
        string textoSinNo = texto;
        textoSinNo.erase(posNoMid, 4);
        return { NO, ' ', { parsearEspanol(textoSinNo) } };
    }

    // 6. Átomo Simple
    if (diccionarioAtomos.find(texto) == diccionarioAtomos.end()) {
        diccionarioAtomos[texto] = siguienteVariable++;
    }
    return { ATOMO, diccionarioAtomos[texto], {} };
}

string aStringFormula(const Formula& f) {
    if (f.tipo == ATOMO) return string(1, f.var);
    if (f.tipo == NO) return "¬" + aStringFormula(f.sub[0]);
    if (f.tipo == Y) return "(" + aStringFormula(f.sub[0]) + " ∧ " + aStringFormula(f.sub[1]) + ")";
    if (f.tipo == O) return "(" + aStringFormula(f.sub[0]) + " ∨ " + aStringFormula(f.sub[1]) + ")";
    if (f.tipo == SI_ENTONCES) return "(" + aStringFormula(f.sub[0]) + " → " + aStringFormula(f.sub[1]) + ")";
    if (f.tipo == BICONDICIONAL) return "(" + aStringFormula(f.sub[0]) + " ↔ " + aStringFormula(f.sub[1]) + ")";
    return "";
}


// MOTOR DE TABLEAUX SEMÁNTICOS


bool esLiteral(const Formula& f) {
    return f.tipo == ATOMO || (f.tipo == NO && f.sub[0].tipo == ATOMO);
}

bool resolverTableau(vector<Formula> formulas, string prefijo = "") {
    // 1. Verificación de Contradicción
    for (const auto& f1 : formulas) {
        for (const auto& f2 : formulas) {
            if (f1.tipo == ATOMO && f2.tipo == NO && f2.sub[0].tipo == ATOMO) {
                if (f1.var == f2.sub[0].var) {
                    cout << prefijo << "└── ✕ CERRADA por contradicción (" << f1.var << " y ¬" << f1.var << ")\n";
                    return false;
                }
            }
        }
    }

    // 2. Buscar fórmula no atómica
    int idx = -1;
    for (size_t i = 0; i < formulas.size(); ++i) {
        if (!esLiteral(formulas[i])) {
            idx = static_cast<int>(i);
            break;
        }
    }

    if (idx == -1) {
        cout << prefijo << "└── ◯ RAMA ABIERTA (Modelo: ";
        for (const auto& f : formulas) cout << aStringFormula(f) << " ";
        cout << ")\n";
        return true;
    }

    Formula actual = formulas[idx];
    formulas.erase(formulas.begin() + idx);

    // Regla Conjunción (α)
    if (actual.tipo == Y) {
        formulas.push_back(actual.sub[0]);
        formulas.push_back(actual.sub[1]);
        return resolverTableau(formulas, prefijo);
    }

    // Regla Disyunción (β)
    if (actual.tipo == O) {
        cout << prefijo << "├── Ramificación por [ " << aStringFormula(actual) << " ]:\n";
        vector<Formula> izq = formulas; izq.push_back(actual.sub[0]);
        vector<Formula> der = formulas; der.push_back(actual.sub[1]);
        bool r1 = resolverTableau(izq, prefijo + "│   ");
        bool r2 = resolverTableau(der, prefijo + "│   ");
        return r1 || r2;
    }

    // Regla Condicional (β)
    if (actual.tipo == SI_ENTONCES) {
        cout << prefijo << "├── Ramificación por [ " << aStringFormula(actual) << " ]:\n";
        vector<Formula> izq = formulas; izq.push_back({ NO, ' ', { actual.sub[0] } });
        vector<Formula> der = formulas; der.push_back(actual.sub[1]);
        bool r1 = resolverTableau(izq, prefijo + "│   ");
        bool r2 = resolverTableau(der, prefijo + "│   ");
        return r1 || r2;
    }

    // Regla Bicondicional (β)
    if (actual.tipo == BICONDICIONAL) {
        cout << prefijo << "├── Ramificación por [ " << aStringFormula(actual) << " ]:\n";
        vector<Formula> izq = formulas; izq.push_back(actual.sub[0]); izq.push_back(actual.sub[1]);
        vector<Formula> der = formulas; der.push_back({ NO, ' ', { actual.sub[0] } }); der.push_back({ NO, ' ', { actual.sub[1] } });
        bool r1 = resolverTableau(izq, prefijo + "│   ");
        bool r2 = resolverTableau(der, prefijo + "│   ");
        return r1 || r2;
    }

    return false;
}


int main() {
    setlocale(LC_ALL, "spanish");

    cout << "===============================================================\n";
    cout << "   ANALIZADOR DE TABLEAUX SEMÁNTICOS (PROYECTO ARBOLES)\n";
    cout << "===============================================================\n\n";

    int numReglas = 0;
    cout << "¿Cuántas reglas/oraciones vas a ingresar?: ";
    if (!(cin >> numReglas) || numReglas <= 0) {
        cout << "Entrada inválida.\n";
        return 1;
    }
    cin.ignore();

    vector<Formula> baseConocimiento;
    cout << "\nIngresa las reglas en español una por una:\n\n";

    for (int i = 0; i < numReglas; ++i) {
        string linea;
        cout << " Regla " << (i + 1) << ": ";
        getline(cin, linea);
        if (linea.empty()) { --i; continue; }
        baseConocimiento.push_back(parsearEspanol(linea));
    }

    cout << "\n===============================================================\n";
    cout << " 1. TABLA DE ÁTOMOS DETECTADOS\n";
    cout << "===============================================================\n";
    for (const auto& par : diccionarioAtomos) {
        cout << "  Variable '" << par.second << "'  <==>  \"" << par.first << "\"\n";
    }

    cout << "\n===============================================================\n";
    cout << " 2. FORMALIZACIÓN LÓGICA\n";
    cout << "===============================================================\n";
    for (size_t i = 0; i < baseConocimiento.size(); ++i) {
        cout << "  R" << (i + 1) << ": " << aStringFormula(baseConocimiento[i]) << "\n";
    }

    cout << "\n===============================================================\n";
    cout << " 3. ÁRBOL SEMÁNTICO (TABLEAU)\n";
    cout << "===============================================================\n\n";
    
    bool esSatisfacible = resolverTableau(baseConocimiento);

    cout << "\n===============================================================\n";
    cout << " 4. RESULTADO FINAL\n";
    cout << "===============================================================\n";
    if (esSatisfacible) {
        cout << " RESULTADO: La Base de Conocimiento es SATISFACIBLE.\n";
    } else {
        cout << " RESULTADO: La Base de Conocimiento es INSATISFACIBLE (Contradicción).\n";
    }

    return 0;
}