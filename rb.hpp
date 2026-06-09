#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cctype>

using namespace std;

// Estrutura para armazenar as métricas do algoritmo requeridas pelo professor
struct Metrics {
    long long comparisons = 0;
    long long rotations = 0;
    long long insertions = 0;
    long long removals = 0;
    double executionTimeMs = 0;
};

// Enumeração para representar as cores permitidas em uma árvore Rubro-Negra
enum Color {
    RED,
    BLACK
};

// Nó da árvore Rubro-Negra utilizando Templates para chaves (K) e valores (V)
template<typename K, typename V>
struct RBNode {
    K key;
    V value;
    Color color; // Propriedade de cor essencial para manter o balanceamento aproximado

    RBNode* left;
    RBNode* right;
    RBNode* parent;

    // Construtor do nó: por padrão, todo nó novo é inserido como VERMELHO (RED)
    // Isso evita violar a propriedade da altura preta (black-height) da árvore
    RBNode(const K& k, const V& v) {
        key = k;
        value = v;
        color = RED;
        left = nullptr;
        right = nullptr;
        parent = nullptr;
    }
};

// Implementação do Dicionário baseado em Árvore Rubro-Negra (Red-Black Tree)
template<typename K, typename V>
class RBDictionary {
private:
    RBNode<K,V>* root;

public:
    Metrics metrics; // Instância global de métricas da árvore

    RBDictionary() {
        root = nullptr;
    }

    ~RBDictionary() {
        clear(); // Evita vazamento de memória liberando os nós ao destruir o objeto
    }

    RBNode<K,V>* getRoot() {
        return root;
    }

private:
    // Rotação à Esquerda (Pivô: x)
    // Reorganiza os ponteiros preservando a propriedade de Árvore Binária de Busca (ABB)
    void rotateLeft(RBNode<K,V>* x) {
        metrics.rotations++; // Incrementa contador de rotações

        RBNode<K,V>* y = x->right;
        x->right = y->left; // O filho esquerdo de Y vira o filho direito de X

        if(y->left)
            y->left->parent = x;

        y->parent = x->parent; // Ajusta o pai de Y

        // Atualiza o ponteiro do pai de X para apontar para Y
        if(x->parent == nullptr)
            root = y; // Se X era a raiz, Y se torna a nova raiz
        else if(x == x->parent->left)
            x->parent->left = y;
        else
            x->parent->right = y;

        y->left = x;   // Coloca X como filho esquerdo de Y
        x->parent = y; // Atualiza o pai de X
    }

    // Rotação à Direita (Pivô: y)
    // Operação inversa da rotação à esquerda
    void rotateRight(RBNode<K,V>* y) {
        metrics.rotations++; // Incrementa contador de rotações

        RBNode<K,V>* x = y->left;
        y->left = x->right; // O filho direito de X vira o filho esquerdo de Y

        if(x->right)
            x->right->parent = y;

        x->parent = y->parent; // Ajusta o pai de X

        // Atualiza o ponteiro do pai de Y para apontar para X
        if(y->parent == nullptr)
            root = x; // Se Y era a raiz, X se torna a nova raiz
        else if(y == y->parent->left)
            y->parent->left = x;
        else
            y->parent->right = x;

        x->right = y;  // Coloca Y como filho direito de X
        y->parent = x; // Atualiza o pai de Y
    }

public:
    // Verifica se uma chave existe na árvore (Retorna true ou false)
    bool contains(const K& key) {
        RBNode<K,V>* cur = root;
        while(cur) {
            metrics.comparisons++; // Comparação de igualdade
            if(key == cur->key) return true;

            metrics.comparisons++; // Comparação de maior/menor
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }
        return false;
    }

    // Busca uma chave e retorna o ponteiro para o seu valor (permite alteração direta)
    V* find(const K& key) {
        RBNode<K,V>* cur = root;
        while(cur) {
            metrics.comparisons++;
            if(key == cur->key) return &cur->value;

            metrics.comparisons++;
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }
        return nullptr; // Não encontrou a chave
    }

private:
    // Função corretiva pós-inserção para consertar possíveis violações de cor (ex: Pai e Filho Vermelhos)
    void fixInsert(RBNode<K,V>* node) {
        // Enquanto o pai do nó atual for VERMELHO, temos uma violação das regras RB
        while(node != root && node->parent->color == RED) {
            RBNode<K,V>* parent = node->parent;
            RBNode<K,V>* grand = parent->parent; // O avô sempre existe se o pai é vermelho (raiz nunca é vermelha)

            // CASO A: O pai de 'node' é o filho ESQUERDO do avô
            if(parent == grand->left) {
                RBNode<K,V>* uncle = grand->right; // Tio do nó atual

                // Caso 1: O tio também é VERMELHO -> Apenas recolorimos o pai, tio e avô
                if(uncle && uncle->color == RED) {
                    parent->color = BLACK;
                    uncle->color = BLACK;
                    grand->color = RED;
                    node = grand; // Passa o problema para cima (para o avô)
                }
                // Caso 2 ou 3: O tio é PRETO (nullptr é considerado preto)
                else {
                    // Caso 2: O nó atual é o filho DIREITO (Ziguezague) -> Rotação à esquerda no pai
                    if(node == parent->right) {
                        node = parent;
                        rotateLeft(node);
                        parent = node->parent;
                        grand = parent->parent;
                    }
                    // Caso 3: O nó atual é o filho ESQUERDO (Linha reta) -> Ajusta cores e rotaciona o avô à direita
                    parent->color = BLACK;
                    grand->color = RED;
                    rotateRight(grand);
                }
            }
            // CASO B: O pai de 'node' é o filho DIREITO do avô (Espelho do CASO A)
            else {
                RBNode<K,V>* uncle = grand->left;

                // Caso 1: O tio é VERMELHO -> Recolorização
                if(uncle && uncle->color == RED) {
                    parent->color = BLACK;
                    uncle->color = BLACK;
                    grand->color = RED;
                    node = grand;
                }
                // Caso 2 ou 3: O tio é PRETO
                else {
                    // Caso 2: O nó atual é o filho ESQUERDO (Ziguezague) -> Rotação à direita no pai
                    if(node == parent->left) {
                        node = parent;
                        rotateRight(node);
                        parent = node->parent;
                        grand = parent->parent;
                    }
                    // Caso 3: O nó atual é o filho DIREITO (Linha reta) -> Ajusta cores e rotaciona o avô à esquerda
                    parent->color = BLACK;
                    grand->color = RED;
                    rotateLeft(grand);
                }
            }
        }
        // Propriedade 1 Básica: A raiz da árvore deve sempre ser PRETA
        root->color = BLACK;
    }

public:
    // Insere uma nova chave/valor ou atualiza se ela já existir
    void insert(const K& key, const V& value) {
        RBNode<K,V>* parent = nullptr;
        RBNode<K,V>* cur = root;

        // Descida padrão de Árvore Binária de Busca para localizar o local correto de inserção
        while(cur) {
            parent = cur;
            metrics.comparisons++;
            if(key == cur->key) {
                cur->value = value; // Chave já existe: apenas atualiza o valor
                return;
            }

            metrics.comparisons++;
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }

        // Instancia o novo nó como VERMELHO por padrão
        RBNode<K,V>* node = new RBNode<K,V>(key, value);
        node->parent = parent;

        if(parent == nullptr)
            root = node; // Árvore vazia: vira raiz
        else if(key < parent->key)
            parent->left = node;
        else
            parent->right = node;

        metrics.insertions++;

        // Executa o algoritmo corretivo de cores e rotações
        fixInsert(node);
    }

    // Atualiza o valor de uma chave existente
    void update(const K& key, const V& value) {
        RBNode<K,V>* cur = root;
        while(cur) {
            metrics.comparisons++;
            if(key == cur->key) {
                cur->value = value;
                return;
            }
            metrics.comparisons++;
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }
    }

private:
    // Auxiliar para encontrar o menor nó de uma subárvore (sucessor em-ordem)
    RBNode<K,V>* minimum(RBNode<K,V>* node) {
        while(node && node->left) {
            node = node->left;
        }
        return node;
    }

    // Move subárvores substituindo o nó 'u' pelo nó 'v' dentro da estrutura de pais
    void transplant(RBNode<K,V>* u, RBNode<K,V>* v) {
        if(u->parent == nullptr)
            root = v;
        else if(u == u->parent->left)
            u->parent->left = v;
        else
            u->parent->right = v;

        if(v)
            v->parent = u->parent;
    }

    // Retorna a cor de um nó de forma segura (nós nulos/ponteiros vazios são sempre PRETOS)
    Color colorOf(RBNode<K,V>* node) {
        if(node == nullptr)
            return BLACK;
        return node->color;
    }

    // Função corretiva pós-remoção para reajustar o balanço quando um nó PRETO é removido
    void fixDelete(RBNode<K,V>* x, RBNode<K,V>* parent) {
        // O loop roda enquanto o nó substituto for preto e não chegarmos na raiz
        while(x != root && colorOf(x) == BLACK) {
            // Se X é o filho esquerdo do pai
            if(x == (parent ? parent->left : nullptr)) {
                RBNode<K,V>* w = parent->right; // Irmão de X

                // Caso 1: O irmão W é VERMELHO
                if(colorOf(w) == RED) {
                    w->color = BLACK;
                    parent->color = RED;
                    rotateLeft(parent);
                    w = parent->right; // Atualiza o irmão após a rotação
                }

                // Caso 2: O irmão W é PRETO e ambos os filhos de W são PRETOS
                if(colorOf(w->left) == BLACK && colorOf(w->right) == BLACK) {
                    w->color = RED;
                    x = parent; // Joga o problema para o pai
                    parent = x->parent;
                }
                else {
                    // Caso 3: O irmão W é PRETO, seu filho esquerdo é VERMELHO e o direito é PRETO
                    if(colorOf(w->right) == BLACK) {
                        if(w->left) w->left->color = BLACK;
                        w->color = RED;
                        rotateRight(w);
                        w = parent->right;
                    }
                    // Caso 4: O irmão W é PRETO e seu filho direito é VERMELHO
                    w->color = parent->color;
                    parent->color = BLACK;
                    if(w->right) w->right->color = BLACK;
                    rotateLeft(parent);
                    x = root; // Termina o loop
                    break;
                }
            }
            // Se X é o filho direito do pai (Espelho da lógica acima)
            else {
                RBNode<K,V>* w = parent->left; // Irmão de X

                // Caso 1: O irmão W é VERMELHO
                if(colorOf(w) == RED) {
                    w->color = BLACK;
                    parent->color = RED;
                    rotateRight(parent);
                    w = parent->left;
                }

                // Caso 2: O irmão W é PRETO e ambos os filhos de W são PRETOS
                if(colorOf(w->right) == BLACK && colorOf(w->left) == BLACK) {
                    w->color = RED;
                    x = parent;
                    parent = x->parent;
                }
                else {
                    // Caso 3: O irmão W é PRETO, seu filho direito é VERMELHO e o esquerdo é PRETO
                    if(colorOf(w->left) == BLACK) {
                        if(w->right) w->right->color = BLACK;
                        w->color = RED;
                        rotateLeft(w);
                        w = parent->left;
                    }
                    // Caso 4: O irmão W é PRETO e seu filho esquerdo é VERMELHO
                    w->color = parent->color;
                    parent->color = BLACK;
                    if(w->left) w->left->color = BLACK;
                    rotateRight(parent);
                    x = root;
                    break;
                }
            }
        }
        if(x) x->color = BLACK; // Força o nó final a ser preto para manter estabilidade
    }

public:
    // Remove um nó baseado na sua chave
    void remove(const K& key) {
        RBNode<K,V>* z = root;

        // Procura o nó 'z' que carrega a chave informada
        while(z) {
            metrics.comparisons++;
            if(key == z->key) break;

            metrics.comparisons++;
            if(key < z->key)
                z = z->left;
            else
                z = z->right;
        }

        if(z == nullptr) return; // Chave não existe na árvore

        metrics.removals++;

        RBNode<K,V>* y = z;
        RBNode<K,V>* x = nullptr;
        RBNode<K,V>* xParent = nullptr;
        Color originalColor = y->color; // Guardamos a cor original para saber se violou o black-height

        // Caso A: Nó não tem filho à esquerda
        if(z->left == nullptr) {
            x = z->right;
            xParent = z->parent;
            transplant(z, z->right);
        }
        // Caso B: Nó não tem filho à direita
        else if(z->right == nullptr) {
            x = z->left;
            xParent = z->parent;
            transplant(z, z->left);
        }
        // Caso C: Nó possui dois filhos válidos
        else {
            y = minimum(z->right); // Encontra o sucessor mínimo da subárvore direita
            originalColor = y->color;
            x = y->right;

            if(y->parent == z) {
                xParent = y;
                if(x) x->parent = y;
            } else {
                xParent = y->parent;
                transplant(y, y->right);
                y->right = z->right;
                y->right->parent = y;
            }

            transplant(z, y);
            y->left = z->left;
            y->left->parent = y;
            y->color = z->color; // O sucessor assume a cor do nó removido para manter balanceamento
        }

        delete z; // Libera a memória do nó deletado

        // Se a cor do nó removido/deslocado era PRETA, ativamos o fixDelete para ajustar as propriedades
        if(originalColor == BLACK) {
            fixDelete(x, xParent);
        }
    }

private:
    // Destrutor iterativo utilizando uma pilha para evitar estouro da pilha de chamadas (Stack Overflow)
    void destroyIterative() {
        if(root == nullptr) return;

        vector<RBNode<K,V>*> st;
        st.push_back(root);

        while(!st.empty()) {
            RBNode<K,V>* node = st.back();
            st.pop_back();

            if(node->left) st.push_back(node->left);
            if(node->right) st.push_back(node->right);

            delete node;
        }
        root = nullptr;
    }

public:
    void clear() {
        destroyIterative();
    }

private:
    // Percurso In-Order (Esquerda, Raiz, Direita) Iterativo para exportação em ordem alfabética
    void inorderIterative(vector<pair<K,V>>& result) {
        vector<RBNode<K,V>*> st;
        RBNode<K,V>* cur = root;

        while(cur || !st.empty()) {
            while(cur) {
                st.push_back(cur);
                cur = cur->left; // Avança o máximo possível para a esquerda
            }

            cur = st.back();
            st.pop_back();

            result.push_back({cur->key, cur->value}); // Processa o nó atual
            cur = cur->right; // Muda para o ramo da direita
        }
    }

public:
    // Transforma a estrutura da árvore em um vetor padrão ordenado pelas chaves
    vector<pair<K,V>> toVector() {
        vector<pair<K,V>> result;
        inorderIterative(result);
        return result;
    }
};

// Classe utilitária responsável por ler o texto bruto e sanitizar palavras
class TextProcessor {
public:
    static vector<string> extractWords(const string& filename) {
        vector<string> words;
        ifstream file(filename);

        if(!file.is_open()) {
            cerr << "Erro ao abrir arquivo: " << filename << endl;
            return words;
        }

        string current;
        char c;

        // Processamento caractere por caractere
        while(file.get(c)) {
            unsigned char uc = static_cast<unsigned char>(c);

            // Mantém apenas caracteres alfanuméricos e hífens estruturais
            if(isalpha(uc) || isdigit(uc) || c == '-') {
                current += static_cast<char>(tolower(uc)); // Converte para caixa baixa
            } else {
                if(!current.empty()) {
                    words.push_back(current);
                    current.clear();
                }
            }
        }

        if(!current.empty())
            words.push_back(current);

        file.close();
        return words;
    }
};

// Grava o relatório de dados em formato CSV para planilhas
class CSVWriter {
public:
    template<typename K, typename V>
    static void writeCSV(const string& filename, vector<pair<K,V>>& data) {
        ofstream out(filename);
        if(!out.is_open()) {
            cerr << "Erro ao criar CSV\n";
            return;
        }

        out << "palavra,frequencia\n"; // Cabeçalho do arquivo estruturado
        for(auto& p : data) {
            out << p.first << "," << p.second << "\n";
        }
        out.close();
    }
};

// Fachada controladora encarregada do pipeline de processamento utilizando a Árvore Rubro-Negra
class FrequencyCounterRB {
private:
    RBDictionary<string,int> dict;

public:
    void process(const string& inputFile, const string& outputFile) {
        // Inicia cronômetro de desempenho
        auto start = chrono::high_resolution_clock::now();

        // 1. Extrai as palavras limpas do arquivo texto
        vector<string> words = TextProcessor::extractWords(inputFile);

        // 2. Popula o dicionário Rubro-Negro calculando as recorrências
        for(const string& word : words) {
            int* value = dict.find(word);
            if(value)
                (*value)++; // Palavra repetida encontrada: incrementa contador
            else
                dict.insert(word, 1); // Palavra inédita: inicia com frequência 1
        }

        // Finaliza o cronômetro
        auto end = chrono::high_resolution_clock::now();
        dict.metrics.executionTimeMs = chrono::duration<double, milli>(end - start).count();

        // 3. Coleta os elementos organizados pela travessia in-order e salva em CSV
        vector<pair<string,int>> data = dict.toVector();
        CSVWriter::writeCSV(outputFile, data);

        // Imprime os contadores estatísticos na tela
        printMetrics(data.size());
    }

private:
    void printMetrics(size_t uniqueWords) {
        cout << "\n";
        cout << "===== RUBRO-NEGRA =====\n";
        cout << "Palavras distintas: " << uniqueWords << "\n";
        cout << "Comparacoes:        " << dict.metrics.comparisons << "\n";
        cout << "Insercoes:          " << dict.metrics.insertions << "\n";
        cout << "Remocoes:           " << dict.metrics.removals << "\n";
        cout << "Rotacoes:           " << dict.metrics.rotations << "\n";
        cout << "Tempo (ms):         " << dict.metrics.executionTimeMs << "\n";
        cout << "\nCSV gerado com sucesso.\n";
    }
};

// Manual simplificado de chamadas via console
void printHelp() {
    cout << "\n=====================================\n";
    cout << "CONTADOR DE FREQUENCIA - RB\n";
    cout << "=====================================\n\n";
    cout << "Uso:\n\n";
    cout << "  freq_rb arquivo.txt\n\n";
    cout << "Exemplos:\n\n";
    cout << "  freq_rb livro.txt\n";
    cout << "  freq_rb domcasmurro.txt\n\n";
    cout << "Saida:\n";
    cout << "  resultado.csv\n\n";
    cout << "Formato CSV:\n";
    cout << "  palavra,frequencia\n\n";
}

int main(int argc, char* argv[]) {
    // Desvincula canais C/C++ de input/output padrão para melhorar o fluxo de processamento de texto massivo
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    if(argc == 1) {
        printHelp();
        return 0;
    }

    string arg1 = argv[1];
    if(arg1 == "-h" || arg1 == "--help" || arg1 == "help") {
        printHelp();
        return 0;
    }

    string inputFile = argv[1];
    FrequencyCounterRB counter;

    // Dispara a execução principal do contador de frequência
    counter.process(inputFile, "resultado.csv");

    return 0;
}