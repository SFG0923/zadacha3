#include <iostream>
#include <stdexcept>

// --- Абстрактные классы ---

// Абстрактный класс итератора
template <typename T>
class Iterator {
public:
    virtual ~Iterator() {}
    virtual void start() = 0; // начать работу
    virtual T& get_element() = 0; // получить очередной элемент
    virtual void next() = 0; // сдвинуть итератор
    virtual bool is_done() const = 0; // проверка, все ли проитерировано
};

// Абстрактный класс списка
template <typename T>
class List {
public:
    virtual ~List() {}                            
    virtual void insert(Iterator<T>& it, const T& value) = 0; // вставить элемент
    virtual void remove(Iterator<T>& it) = 0; // удалить элемент
    virtual Iterator<T>* find(const T& value) = 0; // найти первое вхождение
    virtual void make_empty() = 0; // сделать список пустым
    virtual bool is_empty() const = 0; // проверка на пустоту
    virtual size_t size() const = 0; // количество элементов
    virtual Iterator<T>* get_begin() = 0; // итератор на первый элемент
};

// --- Реализация ---

template <typename T>
class CircularList : public List<T> {
private:
    struct Node {
        T data;
        Node* next;
        Node* prev;
        Node(const T& val = T()) : data(val), next(nullptr), prev(nullptr) {}
    };

    Node* dummy; // буферный элемент
    size_t count;

public:
    // Внутренний класс итератора
    class ListIterator : public Iterator<T> {
    private:
        Node* current;
        Node* dummy_ptr;

    public:
        ListIterator(Node* node, Node* d) : current(node), dummy_ptr(d) {}

        void start() override {
            current = dummy_ptr->next;
        }

        T& get_element() override {
            if (current == dummy_ptr) throw std::out_of_range("Iterator is at dummy node");
            return current->data;
        }

        void next() override {
            if (current != dummy_ptr) current = current->next;
        }

        bool is_done() const override {
            return current == dummy_ptr;
        }

        Node* get_node() const { return current; }
        void set_node(Node* node) { current = node; }
    };

    // Конструктор по умолчанию
    CircularList() : count(0) {
        dummy = new Node();
        dummy->next = dummy;
        dummy->prev = dummy;
    }

    // Деструктор
    ~CircularList() {
        make_empty();
        delete dummy;
    }

    // Конструктор копирования
    CircularList(const CircularList& other) : CircularList() {
        Node* temp = other.dummy->next;
        while (temp != other.dummy) {
            push_back(temp->data);
            temp = temp->next;
        }
    }

    // Конструктор перемещения
    CircularList(CircularList&& other) noexcept : dummy(other.dummy), count(other.count) {
        other.dummy = new Node();
        other.dummy->next = other.dummy;
        other.dummy->prev = other.dummy;
        other.count = 0;
    }

    // Оператор присваивания
    CircularList& operator=(const CircularList& other) {
        if (this != &other) {
            make_empty();
            Node* temp = other.dummy->next;
            while (temp != other.dummy) {
                push_back(temp->data);
                temp = temp->next;
            }
        }
        return *this;
    }

    // Вспомогательный метод для добавления в конец
    void push_back(const T& value) {
        Node* newNode = new Node(value);
        Node* last = dummy->prev;
        newNode->next = dummy;
        newNode->prev = last;
        last->next = newNode;
        dummy->prev = newNode;
        count++;
    }

    // Реализация методов базового класса
    void insert(Iterator<T>& it, const T& value) override {
        auto& listIt = static_cast<ListIterator&>(it);
        Node* currNode = listIt.get_node();
        Node* newNode = new Node(value);

        newNode->next = currNode;
        newNode->prev = currNode->prev;
        currNode->prev->next = newNode;
        currNode->prev = newNode;

        listIt.set_node(newNode); // Итератор остается на вставленном элементе
        count++;
    }

    void remove(Iterator<T>& it) override {
        auto& listIt = static_cast<ListIterator&>(it);
        Node* toDelete = listIt.get_node();
        if (toDelete == dummy) return;

        listIt.set_node(toDelete->next);
        toDelete->prev->next = toDelete->next;
        toDelete->next->prev = toDelete->prev;

        delete toDelete;
        count--;
    }

    Iterator<T>* find(const T& value) override {
        Node* temp = dummy->next;
        while (temp != dummy) {
            if (temp->data == value) return new ListIterator(temp, dummy);
            temp = temp->next;
        }
        return new ListIterator(dummy, dummy);
    }

    void make_empty() override {
        Node* temp = dummy->next;
        while (temp != dummy) {
            Node* next = temp->next;
            delete temp;
            temp = next;
        }
        dummy->next = dummy;
        dummy->prev = dummy;
        count = 0;
    }

    bool is_empty() const override { return count == 0; }
    size_t size() const override { return count; }

    Iterator<T>* get_begin() override {
        return new ListIterator(dummy->next, dummy);
    }
};

// --- Проверка методов ---

int main() {
    CircularList<int> myList;

    std::cout << "List is empty: " << (myList.is_empty() ? "Yes" : "No") << std::endl;

    // Тест вставки
    auto it = myList.get_begin();
    myList.insert(*it, 10); // [10]
    myList.insert(*it, 20); // [20, 10]
    myList.insert(*it, 30); // [30, 20, 10]
    delete it;

    std::cout << "Size after inserts: " << myList.size() << std::endl;

    // Вывод элементов через итератор
    std::cout << "Elements: ";
    auto it_print = myList.get_begin();
    for (it_print->start(); !it_print->is_done(); it_print->next()) {
        std::cout << it_print->get_element() << " ";
    }
    std::cout << std::endl;

    // Тест поиска
    auto it_found = myList.find(20);
    if (!it_found->is_done()) {
        std::cout << "Found element: " << it_found->get_element() << std::endl;
        // Тест удаления найденного
        myList.remove(*it_found);
        std::cout << "Deleted 20. New size: " << myList.size() << std::endl;
    }
    delete it_found;
    delete it_print;

    // Очистка
    myList.make_empty();
    std::cout << "Size after make_empty: " << myList.size() << std::endl;

    return 0;
}
