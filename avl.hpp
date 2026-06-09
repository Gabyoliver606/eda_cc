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

// Nó da árvore AVL utilizando Templates para chaves (K) e valores (V)
template<typename K, typename V>
struct AVLNode {
    K key;
    V value;

    AVLNode* left;
    AVLNode* right;
    AVLNode* parent; // Guardar o pai facilita o rebalanceamento iterativo/subida na árvore

    int height; // Necessário para calcular o fator de balanceamento

    // Construtor do nó: todo nó novo nasce como folha e altura = 1
    AVLNode(const K& k, const V& v)
        : key(k), value(v), left(nullptr), right(nullptr), parent(nullptr), height(1) {}
};

// Implementação do Dicionário baseado em Árvore AVL
template<typename K, typename V>
class AVLDictionary {
private:
    AVLNode<K,V>* root;

public:
    Metrics metrics; // Instância global de métricas da árvore

    AVLDictionary() {
        root = nullptr;
    }

    ~AVLDictionary() {
        clear(); // Evita vazamento de memória deletando os nós ao destruir o objeto
    }

    bool empty() const {
        return root == nullptr;
    }

    AVLNode<K,V>* getRoot() {
        return root;
    }

private:
    // Retorna a altura de um nó de forma segura (se for nulo, a altura é 0)
    int height(AVLNode<K,V>* node) {
        if(node == nullptr) return 0;
        return node->height;
    }

    // Atualiza a altura do nó atual baseado na maior altura entre seus filhos (+ 1 dele mesmo)
    void updateHeight(AVLNode<K,V>* node) {
        if(node == nullptr) return;
        int hl = height(node->left);
        int hr = height(node->right);
        node->height = max(hl, hr) + 1;
    }

    // Calcula o Fator de Balanceamento: FB = altura_esquerda - altura_direita
    int balanceFactor(AVLNode<K,V>* node) {
        if(node == nullptr) return 0;
        return height(node->left) - height(node->right);
    }

    // Rotação à Direita (Caso Esquerda-Esquerda)
    AVLNode<K,V>* rotateRight(AVLNode<K,V>* y) {
        metrics.rotations++; // Incrementa contador de rotações

        AVLNode<K,V>* x = y->left;
        AVLNode<K,V>* t2 = x->right;

        // Executa a rotação propriamente dita
        x->right = y;
        y->left = t2;

        // Ajustando os ponteiros de 'parent' (pai) dos nós movidos
        if(t2) t2->parent = y;

        x->parent = y->parent;
        y->parent = x;

        // Atualiza o ponteiro do pai de Y para apontar para o novo topo da subárvore (X)
        if(x->parent) {
            if(x->parent->left == y)
                x->parent->left = x;
            else
                x->parent->right = x;
        } else {
            root = x; // Se Y era a raiz, X vira a nova raiz da árvore
        }

        // Recalcula as alturas modificadas (de baixo para cima)
        updateHeight(y);
        updateHeight(x);

        return x;
    }

    // Rotação à Esquerda (Caso Direita-Direita)
    AVLNode<K,V>* rotateLeft(AVLNode<K,V>* x) {
        metrics.rotations++;

        AVLNode<K,V>* y = x->right;
        AVLNode<K,V>* t2 = y->left;

        // Executa a rotação
        y->left = x;
        x->right = t2;

        // Ajustando os ponteiros de 'parent' (pai)
        if(t2) t2->parent = x;

        y->parent = x->parent;
        x->parent = y;

        // Atualiza o ponteiro do pai de X para apontar para o novo topo (Y)
        if(y->parent) {
            if(y->parent->left == x)
                y->parent->left = y;
            else
                y->parent->right = y;
        } else {
            root = y;
        }

        // Recalcula as alturas modificadas
        updateHeight(x);
        updateHeight(y);

        return y;
    }

    // Função que sobe na árvore a partir de um nó rebalanceando onde for necessário
    void rebalance(AVLNode<K,V>* node) {
        while(node) {
            updateHeight(node); // Atualiza a altura do nó atual
            int bf = balanceFactor(node);

            // Caso 1: Desbalanceamento para a Esquerda (FB > 1)
            if(bf > 1) {
                // Caso Esquerda-Direita (necessita de rotação dupla)
                if(balanceFactor(node->left) < 0) {
                    rotateLeft(node->left);
                }
                node = rotateRight(node);
            }
            // Caso 2: Desbalanceamento para a Direita (FB < -1)
            else if(bf < -1) {
                // Caso Direita-Esquerda (necessita de rotação dupla)
                if(balanceFactor(node->right) > 0) {
                    rotateRight(node->right);
                }
                node = rotateLeft(node);
            }

            // Sobe para o pai para continuar verificando até a raiz
            node = node->parent;
        }
    }

public:
    // Verifica se uma chave existe na árvore (Retorna true ou false)
    bool contains(const K& key) {
        AVLNode<K,V>* cur = root;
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
        AVLNode<K,V>* cur = root;
        while(cur) {
            metrics.comparisons++;
            if(key == cur->key) return &cur->value;

            metrics.comparisons++;
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }
        return nullptr; // Não achou
    }

    // Insere uma nova chave/valor ou atualiza o valor se a chave já existir
    void insert(const K& key, const V& value) {
        // Se a árvore estiver vazia, o novo nó vira a raiz
        if(root == nullptr) {
            root = new AVLNode<K,V>(key, value);
            metrics.insertions++;
            return;
        }

        AVLNode<K,V>* parent = nullptr;
        AVLNode<K,V>* cur = root;

        // Descendo na árvore para achar a posição correta de inserção (Lógica de ABP)
        while(cur) {
            parent = cur;
            metrics.comparisons++;
            if(key == cur->key) {
                cur->value = value; // Chave repetida: apenas atualiza o valor
                return;
            }

            metrics.comparisons++;
            if(key < cur->key)
                cur = cur->left;
            else
                cur = cur->right;
        }

        // Cria o novo nó e vincula ao pai encontrado
        AVLNode<K,V>* node = new AVLNode<K,V>(key, value);
        node->parent = parent;

        if(key < parent->key)
            parent->left = node;
        else
            parent->right = node;

        metrics.insertions++;

        // Importante: Dispara o rebalanceamento subindo a partir do pai do nó inserido
        rebalance(parent);
    }

    // Atualiza o valor de uma chave existente (Lógica idêntica ao find/insert)
    void update(const K& key, const V& value) {
        AVLNode<K,V>* cur = root;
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
    // Auxiliar para achar o menor nó de uma subárvore (mais à esquerda possível)
    AVLNode<K,V>* minimum(AVLNode<K,V>* node) {
        while(node && node->left)
            node = node->left;
        return node;
    }

public:
    // Remove um nó da árvore dada uma chave
    void remove(const K& key) {
        AVLNode<K,V>* node = root;

        // 1º Passo: Localizar o nó a ser removido
        while(node) {
            metrics.comparisons++;
            if(key == node->key) break;

            metrics.comparisons++;
            if(key < node->key)
                node = node->left;
            else
                node = node->right;
        }

        if(node == nullptr) return; // Chave não foi encontrada

        metrics.removals++;
        AVLNode<K,V>* rebalanceStart = nullptr; // Guarda de onde começará o rebalanceamento

        // 2º Passo: Tratar a remoção
        // Caso A: Nó possui apenas 1 filho ou nenhum (folha)
        if(node->left == nullptr || node->right == nullptr) {
            AVLNode<K,V>* child = node->left ? node->left : node->right;

            if(child) child->parent = node->parent;

            if(node->parent == nullptr) {
                root = child; // O filho vira a nova raiz
            } else {
                if(node == node->parent->left)
                    node->parent->left = child;
                else
                    node->parent->right = child;
            }

            rebalanceStart = node->parent; // O rebalanceamento começará no pai do nó deletado
            delete node;
        } 
        // Caso B: Nó possui dois filhos (substituição pelo sucessor)
        else {
            // Busca o menor elemento da subárvore direita (Sucessor em ordem)
            AVLNode<K,V>* succ = minimum(node->right);

            // Copia os dados do sucessor para o nó atual
            node->key = succ->key;
            node->value = succ->value;

            // Como o sucessor é o menor da direita, ele só pode ter, no máximo, um filho à direita
            AVLNode<K,V>* child = succ->right;

            if(child) child->parent = succ->parent;

            if(succ->parent->left == succ)
                succ->parent->left = child;
            else
                succ->parent->right = child;

            rebalanceStart = succ->parent; // O rebalanceamento começará no pai do sucessor movido
            delete succ;
        }

        // 3º Passo: Rebalancear a árvore a partir do ponto afetado
        rebalance(rebalanceStart);
    }

private:
    // Deleta todos os nós de forma iterativa usando uma pilha para evitar estouro de pilha (Stack Overflow)
    void destroyIterative() {
        if(root == nullptr) return;

        vector<AVLNode<K,V>*> stack;
        stack.push_back(root);

        while(!stack.empty()) {
            AVLNode<K,V>* node = stack.back();
            stack.pop_back();

            if(node->left) stack.push_back(node->left);
            if(node->right) stack.push_back(node->right);

            delete node;
        }
        root = nullptr;
    }

public:
    void clear() {
        destroyIterative();
    }

private:
    // Percurso In-Order (Esquerda, Raiz, Direita) Iterativo para retornar os dados ordenados alfabeticamente
    void inorderIterative(vector<pair<K,V>>& result) {
        vector<AVLNode<K,V>*> st;
        AVLNode<K,V>* cur = root;

        while(cur || !st.empty()) {
            // Vai empilhando tudo para a esquerda
            while(cur) {
                st.push_back(cur);
                cur = cur->left;
            }
            // Retorna o nó do topo, processa ele e move para a direita
            cur = st.back();
            st.pop_back();

            result.push_back({cur->key, cur->value});
            cur = cur->right;
        }
    }

public:
    // Converte a árvore inteira para um vetor ordenado por chave
    vector<pair<K,V>> toVector() {
        vector<pair<K,V>> result;
        inorderIterative(result);
        return result;
    }
};

// Classe responsável por ler o arquivo de texto e quebrar em palavras limpas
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

        // Lê caractere por caractere tratando a caixa e pontuações
        while(file.get(c)) {
            unsigned char uc = static_cast<unsigned char>(c);

            // Permite apenas letras, números e hífens corporificados nas palavras
            if(isalpha(uc) || isdigit(uc) || c == '-') {
                current += static_cast<char>(tolower(uc)); // Converte para minúsculo
            } else {
                if(!current.empty()) {
                    words.push_back(current);
                    current.clear();
                }
            }
        }
        // Trata a última palavra caso o arquivo não termine com um separador
        if(!current.empty()) words.push_back(current);

        file.close();
        return words;
    }
};

// Classe auxiliar para salvar o vetor de dados gerado em formato de planilha CSV
class CSVWriter {
public:
    template<typename K, typename V>
    static void writeCSV(const string& filename, vector<pair<K,V>>& data) {
        ofstream out(filename);
        if(!out.is_open()) {
            cerr << "Erro ao criar CSV\n";
            return;
        }

        out << "palavra,frequencia\n"; // Cabeçalho do CSV
        for(auto& p : data) {
            out << p.first << "," << p.second << "\n";
        }
        out.close();
    }
};

// Fachada/Gerenciador principal que orquestra a contagem de palavras via AVL
class FrequencyCounterAVL {
private:
    AVLDictionary<string,int> dict;

public:
    void process(const string& inputFile, const string& outputFile) {
        // Marcação do tempo inicial de execução
        auto start = chrono::high_resolution_clock::now();

        // 1. Extração das palavras do arquivo
        vector<string> words = TextProcessor::extractWords(inputFile);

        // 2. Alimentação da árvore AVL
        for(const string& word : words) {
            int* value = dict.find(word);
            if(value)
                (*value)++; // Se a palavra já existe, incrementa a frequência
            else
                dict.insert(word, 1); // Se é inédita, insere com frequência inicial = 1
        }

        // Marcação do tempo final de execução
        auto end = chrono::high_resolution_clock::now();
        dict.metrics.executionTimeMs = chrono::duration<double, milli>(end - start).count();

        // 3. Conversão e exportação para CSV (Lista virá ordenada alfabeticamente pela propriedade do In-Order da AVL)
        vector<pair<string,int>> data = dict.toVector();
        CSVWriter::writeCSV(outputFile, data);

        // Imprime os relatórios no console
        printMetrics(data.size());
    }

private:
    void printMetrics(size_t uniqueWords) {
        cout << "\n";
        cout << "===== AVL =====\n";
        cout << "Palavras distintas: " << uniqueWords << "\n";
        cout << "Comparacoes:        " << dict.metrics.comparisons << "\n";
        cout << "Insercoes:          " << dict.metrics.insertions << "\n";
        cout << "Remocoes:           " << dict.metrics.removals << "\n";
        cout << "Rotacoes:           " << dict.metrics.rotations << "\n";
        cout << "Tempo (ms):         " << dict.metrics.executionTimeMs << "\n";
        cout << "\nCSV gerado com sucesso.\n";
    }
};

// Função para exibir instruções de uso no terminal
void printHelp() {
    cout << "\n=====================================\n";
    cout << "CONTADOR DE FREQUENCIA - AVL\n";
    cout << "=====================================\n\n";
    cout << "Uso:\n\n";
    cout << "  freq_avl arquivo.txt\n\n";
    cout << "Exemplos:\n\n";
    cout << "  freq_avl livro.txt\n";
    cout << "  freq_avl domcasmurro.txt\n\n";
    cout << "Saida:\n";
    cout << "  resultado.csv\n\n";
    cout << "Formato CSV:\n";
    cout << "  palavra,frequencia\n\n";
}

int main(int argc, char* argv[]) {
    // Otimização de I/O pura do C++ para agilizar a leitura de arquivos grandes
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    // Se rodar sem parâmetros, exibe a janela de ajuda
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
    FrequencyCounterAVL counter;
    
    // Inicia o processamento
    counter.process(inputFile, "resultado.csv");

    return 0;
}