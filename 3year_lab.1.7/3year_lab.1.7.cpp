#include <windows.h>
#include <iostream>
#include <string>
#include <ctime>

using namespace std;

struct Node {
    int data;
    Node* left;
    Node* right;
};

struct ThreadData {
    Node* node;
    long long sum;
};

CRITICAL_SECTION cs_print;

Node* insertNode(Node* root, int value) {
    if (root == nullptr) {
        Node* newNode = new Node;
        newNode->data = value;
        newNode->left = nullptr;
        newNode->right = nullptr;
        return newNode;
    }

    if (value < root->data) {
        root->left = insertNode(root->left, value);
    }
    else {
        root->right = insertNode(root->right, value);
    }
    return root;
}

void printTree(Node* root, string prefix = "", bool isLeft = false, bool isRoot = true) {
    if (root == nullptr) return;

    cout << prefix;
    if (!isRoot) {
        cout << (isLeft ? "|-- " : "\\-- ");
    }
    cout << root->data << "\n";

    string nextPrefix = prefix + (isRoot ? "" : (isLeft ? "|   " : "    "));

    printTree(root->left, nextPrefix, true, false);
    printTree(root->right, nextPrefix, false, false);
}

void deleteTree(Node* root) {
    if (root == nullptr) return;
    deleteTree(root->left);
    deleteTree(root->right);
    delete root;
}

DWORD WINAPI threadSumFunc(LPVOID param) {
    ThreadData* data = (ThreadData*)param;
    Node* current = data->node;

    HANDLE hThreads[2] = { NULL, NULL };
    ThreadData leftData = { current->left, 0 };
    ThreadData rightData = { current->right, 0 };
    int threadCount = 0;

    if (current->left != nullptr) {
        hThreads[threadCount] = CreateThread(NULL, 0, threadSumFunc, &leftData, 0, NULL);
        threadCount++;
    }

    if (current->right != nullptr) {
        hThreads[threadCount] = CreateThread(NULL, 0, threadSumFunc, &rightData, 0, NULL);
        threadCount++;
    }

    if (threadCount > 0) {
        WaitForMultipleObjects(threadCount, hThreads, TRUE, INFINITE);
        for (int i = 0; i < threadCount; i++) {
            CloseHandle(hThreads[i]);
        }
    }

    data->sum = current->data + leftData.sum + rightData.sum;

    EnterCriticalSection(&cs_print);
    cout << "Поток" << " обработал поддерево от узла (" << current->data
        << ") и насчитал сумму: " << data->sum << "\n";
    LeaveCriticalSection(&cs_print);

    return 0;
}

int main() {
    setlocale(LC_ALL, "Russian");
    srand((unsigned int)time(NULL));

    InitializeCriticalSection(&cs_print);

    int n;
    cout << "Введите количество элементов в дереве: ";
    cin >> n;

    if (n <= 0) {
        cout << "Дерево пустое.\n";
        DeleteCriticalSection(&cs_print);
        return 0;
    }

    Node* root = nullptr;

    cout << "Сгенерированные элементы: ";
    for (int i = 0; i < n; i++) {
        int val = rand() % 99 + 1;
        cout << val << " ";
        root = insertNode(root, val);
    }

    cout << "\n\nСтруктура дерева:\n";
    printTree(root);

    cout << "\n\nРезультаты работы потоков:\n";

    ThreadData rootData = { root, 0 };
    HANDLE hRootThread = CreateThread(NULL, 0, threadSumFunc, &rootData, 0, NULL);

    WaitForSingleObject(hRootThread, INFINITE);
    CloseHandle(hRootThread);

    cout << "\nИтоговая сумма всех элементов дерева: " << rootData.sum << "\n";

    deleteTree(root);
    DeleteCriticalSection(&cs_print);

    return 0;
}
/* Введите количество элементов в дереве: 7
Сгенерированные элементы: 98 77 46 2 82 56 63

Структура дерева:
98
|-- 77
|   |-- 46
|   |   |-- 2
|   |   \-- 56
|   |       \-- 63
|   \-- 82


Результаты работы потоков:
Поток обработал поддерево от узла (82) и насчитал сумму: 82
Поток обработал поддерево от узла (2) и насчитал сумму: 2
Поток обработал поддерево от узла (63) и насчитал сумму: 63
Поток обработал поддерево от узла (56) и насчитал сумму: 119
Поток обработал поддерево от узла (46) и насчитал сумму: 167
Поток обработал поддерево от узла (77) и насчитал сумму: 326
Поток обработал поддерево от узла (98) и насчитал сумму: 424

Итоговая сумма всех элементов дерева: 424*/