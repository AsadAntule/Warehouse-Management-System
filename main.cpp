#include <algorithm>
#include <climits>
#include <iostream>
#include <queue>
#include <stack>
#include <string>
#include <vector>

using namespace std;

// DATA MODELS

struct Location {
  string zone;
  int rack;
  int aisle;
  int bin;
  int nodeId;
};

struct Item {
  int itemID;
  string name;
  int quantity;
  double demandRate;
  Location location;
};

struct ShipmentRequest {
  string type; // "STORE" or "DISPATCH"
  int itemID;
  int qty;
};

struct UndoAction {
  string type; // "NEW", "STOCK"
  int itemID;
  int qtyVal;      // holds old stock qty or indicates a new item delete action
  Item itemBackup; // for restoring a deleted item
};

// Physical locations on the map
string locationNames[5] = {"Loading Dock", "Aisle A (Electronics)",
                           "Aisle B (Apparel)", "Aisle C (Groceries)",
                           "Dispatch Zone"};

// Navigation Graph matrix
int distMatrix[5][5] = {{0, 10, 15, 0, 0},
                        {10, 0, 5, 12, 0},
                        {15, 5, 0, 0, 8},
                        {0, 12, 0, 0, 6},
                        {0, 0, 8, 6, 0}};

// CUSTOM AVL TREE (BST)
struct AVLNode {
  Item data;
  AVLNode *left, *right;
  int height;
  AVLNode(Item d) : data(d), left(nullptr), right(nullptr), height(1) {}
};

int getHeight(AVLNode *n) { return n ? n->height : 0; }
int getBalance(AVLNode *n) {
  return n ? getHeight(n->left) - getHeight(n->right) : 0;
}

AVLNode *rightRotate(AVLNode *y) {
  AVLNode *x = y->left;
  AVLNode *T2 = x->right;
  x->right = y;
  y->left = T2;
  y->height = max(getHeight(y->left), getHeight(y->right)) + 1;
  x->height = max(getHeight(x->left), getHeight(x->right)) + 1;
  return x;
}

AVLNode *leftRotate(AVLNode *x) {
  AVLNode *y = x->right;
  AVLNode *T2 = y->left;
  y->left = x;
  x->right = T2;
  x->height = max(getHeight(x->left), getHeight(x->right)) + 1;
  y->height = max(getHeight(y->left), getHeight(y->right)) + 1;
  return y;
}

// AVL balanced insertion
AVLNode *insertAVL(AVLNode *node, Item val) {
  if (!node)
    return new AVLNode(val);
  if (val.itemID < node->data.itemID)
    node->left = insertAVL(node->left, val);
  else if (val.itemID > node->data.itemID)
    node->right = insertAVL(node->right, val);
  else
    return node;

  node->height = 1 + max(getHeight(node->left), getHeight(node->right));
  int balance = getBalance(node);

  if (balance > 1 && val.itemID < node->left->data.itemID)
    return rightRotate(node);
  if (balance < -1 && val.itemID > node->right->data.itemID)
    return leftRotate(node);
  if (balance > 1 && val.itemID > node->left->data.itemID) {
    node->left = leftRotate(node->left);
    return rightRotate(node);
  }
  if (balance < -1 && val.itemID < node->right->data.itemID) {
    node->right = rightRotate(node->right);
    return leftRotate(node);
  }
  return node;
}

// Helper to update quantity directly inside AVL tree
void updateAVLQty(AVLNode *root, int id, int newQty) {
  if (!root)
    return;
  if (root->data.itemID == id) {
    root->data.quantity = newQty;
    return;
  }
  if (id < root->data.itemID)
    updateAVLQty(root->left, id, newQty);
  else
    updateAVLQty(root->right, id, newQty);
}

// Inorder traversal to display items
void inorderAVL(AVLNode *root) {
  if (!root)
    return;
  inorderAVL(root->left);
  cout << "  ID: " << root->data.itemID << " | Name: " << root->data.name
       << " | Qty: " << root->data.quantity
       << " | Demand Score: " << root->data.demandRate
       << " | Loc: " << root->data.location.zone << "\n";
  inorderAVL(root->right);
}

// Simple BST search
AVLNode *searchAVL(AVLNode *root, int id) {
  if (!root || root->data.itemID == id)
    return root;
  if (id < root->data.itemID)
    return searchAVL(root->left, id);
  return searchAVL(root->right, id);
}

// Helper to remove an item (Standard BST deletion without balancing for
// simplicity)
AVLNode *findMin(AVLNode *node) {
  while (node->left)
    node = node->left;
  return node;
}
AVLNode *deleteAVL(AVLNode *root, int id) {
  if (!root)
    return root;
  if (id < root->data.itemID)
    root->left = deleteAVL(root->left, id);
  else if (id > root->data.itemID)
    root->right = deleteAVL(root->right, id);
  else {
    if (!root->left) {
      AVLNode *temp = root->right;
      delete root;
      return temp;
    } else if (!root->right) {
      AVLNode *temp = root->left;
      delete root;
      return temp;
    }
    AVLNode *temp = findMin(root->right);
    root->data = temp->data;
    root->right = deleteAVL(root->right, temp->data.itemID);
  }
  return root;
}

// CUSTOM HASH TABLE
struct SimpleHashTable {
  vector<Item> buckets[10];

  void insert(Item item) {
    int idx = item.itemID % 10;
    for (auto &it : buckets[idx]) {
      if (it.itemID == item.itemID) {
        it = item;
        return;
      }
    }
    buckets[idx].push_back(item);
  }

  Item *search(int id) {
    int idx = id % 10;
    for (auto &it : buckets[idx]) {
      if (it.itemID == id)
        return &it;
    }
    return nullptr;
  }

  void remove(int id) {
    int idx = id % 10;
    for (auto it = buckets[idx].begin(); it != buckets[idx].end(); ++it) {
      if (it->itemID == id) {
        buckets[idx].erase(it);
        return;
      }
    }
  }
};

// CUSTOM SORT & SEARCH
// Quick Sort based on demandRate (descending)
int partition(vector<Item> &arr, int low, int high) {
  double pivot = arr[high].demandRate;
  int i = low - 1;
  for (int j = low; j < high; j++) {
    if (arr[j].demandRate > pivot) {
      i++;
      swap(arr[i], arr[j]);
    }
  }
  swap(arr[i + 1], arr[high]);
  return i + 1;
}

void quickSort(vector<Item> &arr, int low, int high) {
  if (low < high) {
    int pi = partition(arr, low, high);
    quickSort(arr, low, pi - 1);
    quickSort(arr, pi + 1, high);
  }
}

// Binary Search on itemID (requires sorting itemID ascending first)
int binarySearch(const vector<Item> &arr, int id) {
  int low = 0, high = arr.size() - 1;
  while (low <= high) {
    int mid = low + (high - low) / 2;
    if (arr[mid].itemID == id)
      return mid;
    if (arr[mid].itemID < id)
      low = mid + 1;
    else
      high = mid - 1;
  }
  return -1;
}

// GRAPH NAVIGATION & DIJKSTRA
void runBFS(int start) {
  bool visited[5] = {false};
  queue<int> q;
  q.push(start);
  visited[start] = true;
  cout << "  BFS Tour Path: ";
  while (!q.empty()) {
    int u = q.front();
    q.pop();
    cout << locationNames[u] << " -> ";
    for (int v = 0; v < 5; v++) {
      if (distMatrix[u][v] != 0 && !visited[v]) {
        visited[v] = true;
        q.push(v);
      }
    }
  }
  cout << "End\n";
}

void dfsHelper(int u, bool visited[]) {
  visited[u] = true;
  cout << locationNames[u] << " -> ";
  for (int v = 0; v < 5; v++) {
    if (distMatrix[u][v] != 0 && !visited[v]) {
      dfsHelper(v, visited);
    }
  }
}

void runDFS(int start) {
  bool visited[5] = {false};
  cout << "  DFS Tour Path: ";
  dfsHelper(start, visited);
  cout << "End\n";
}

void runDijkstra(int src, int dest) {
  int dist[5];
  bool visited[5] = {false};
  int parent[5];
  for (int i = 0; i < 5; i++) {
    dist[i] = INT_MAX;
    parent[i] = -1;
  }
  dist[src] = 0;

  for (int count = 0; count < 5; count++) {
    int u = -1, minDist = INT_MAX;
    for (int i = 0; i < 5; i++) {
      if (!visited[i] && dist[i] < minDist) {
        minDist = dist[i];
        u = i;
      }
    }
    if (u == -1)
      break;
    visited[u] = true;

    for (int v = 0; v < 5; v++) {
      if (distMatrix[u][v] != 0 && !visited[v] && dist[u] != INT_MAX &&
          dist[u] + distMatrix[u][v] < dist[v]) {
        dist[v] = dist[u] + distMatrix[u][v];
        parent[v] = u;
      }
    }
  }

  if (dist[dest] == INT_MAX) {
    cout << "  [Error]: Path is not reachable.\n";
    return;
  }

  cout << "  Shortest Distance: " << dist[dest] << " meters\n  Optimal Path: ";
  vector<int> path;
  int curr = dest;
  while (curr != -1) {
    path.push_back(curr);
    curr = parent[curr];
  }
  for (int i = path.size() - 1; i >= 0; i--) {
    cout << locationNames[path[i]];
    if (i > 0)
      cout << " -> ";
  }
  cout << "\n";
}

// SYSTEM DRIVER
int main() {
  AVLNode *root = nullptr;
  SimpleHashTable ht;
  queue<ShipmentRequest> incomingQueue;
  queue<ShipmentRequest> outgoingQueue;
  stack<UndoAction> undoStack;

  // Seed initial products for demonstration
  Item seed1 = {101, "Laptop", 50, 9.2, {"ZoneA", 1, 2, 3, 1}};
  Item seed2 = {105, "Mouse", 120, 8.5, {"ZoneA", 2, 1, 4, 1}};
  Item seed3 = {99, "Keyboard", 5, 4.3, {"ZoneB", 3, 2, 1, 2}};

  root = insertAVL(root, seed1);
  ht.insert(seed1);
  root = insertAVL(root, seed2);
  ht.insert(seed2);
  root = insertAVL(root, seed3);
  ht.insert(seed3);

  int choice;
  do {
    cout << "\n=========================================\n";
    cout << "      WAREHOUSE MANAGEMENT SYSTEM\n";
    cout << "=========================================\n";
    cout << "1. Add Item\n";
    cout << "2. Update Stock\n";
    cout << "3. Search Item\n";
    cout << "4. Add Storage Request\n";
    cout << "5. Add Dispatch Request\n";
    cout << "6. Process Next Request\n";
    cout << "7. Undo Last Action\n";
    cout << "8. Show Dashboard\n";
    cout << "9. Warehouse Navigation (BFS/DFS)\n";
    cout << "10. Shortest Path (Dijkstra)\n";
    cout << "11. Exit\n";
    cout << "=========================================\n";
    cout << "Choice: ";
    cin >> choice;

    switch (choice) {
    case 1: {
      Item item;
      cout << "Enter Item ID: ";
      cin >> item.itemID;
      if (ht.search(item.itemID)) {
        cout << "Item ID already exists!\n";
        break;
      }
      cout << "Enter Name: ";
      cin >> item.name;
      cout << "Enter Qty: ";
      cin >> item.quantity;
      cout << "Enter Demand Rate: ";
      cin >> item.demandRate;
      cout << "Enter Zone Name: ";
      cin >> item.location.zone;
      cout << "Enter Graph Node ID (0-4): ";
      cin >> item.location.nodeId;

      root = insertAVL(root, item);
      ht.insert(item);

      undoStack.push({"NEW", item.itemID, 0, item});
      cout << "Item added successfully.\n";
      break;
    }
    case 2: {
      int id, qty;
      cout << "Enter Item ID: ";
      cin >> id;
      Item *item = ht.search(id);
      if (!item) {
        cout << "Item not found.\n";
        break;
      }
      int oldQty = item->quantity;
      cout << "Current Stock: " << oldQty << "\nEnter New Stock: ";
      cin >> qty;
      item->quantity = qty;
      updateAVLQty(root, id, qty);

      undoStack.push({"STOCK", id, oldQty, *item});
      cout << "Stock updated.\n";
      break;
    }
    case 3: {
      int searchChoice;
      cout << "1. Search by ID (Hash Table - O(1))\n2. Search by ID (AVL Tree "
              "- O(log N))\n3. Search by Name (Linear - O(N))\nChoice: ";
      cin >> searchChoice;
      if (searchChoice == 1 || searchChoice == 2) {
        int id;
        cout << "Enter ID: ";
        cin >> id;
        Item *item = nullptr;
        if (searchChoice == 1)
          item = ht.search(id);
        else {
          AVLNode *res = searchAVL(root, id);
          if (res)
            item = &res->data;
        }
        if (item) {
          cout << "Found: " << item->name << " | Qty: " << item->quantity
               << " | Demand: " << item->demandRate
               << " | Zone: " << item->location.zone << "\n";
        } else
          cout << "Not found.\n";
      } else if (searchChoice == 3) {
        string sname;
        cout << "Enter Name: ";
        cin >> sname;
        vector<Item> listItems;
        // Gather all elements from hashtable buckets
        for (int i = 0; i < 10; i++) {
          for (auto &item : ht.buckets[i])
            listItems.push_back(item);
        }
        bool found = false;
        for (auto &item : listItems) {
          if (item.name == sname) {
            cout << "Found: ID: " << item.itemID << " | Qty: " << item.quantity
                 << " | Zone: " << item.location.zone << "\n";
            found = true;
          }
        }
        if (!found)
          cout << "No item with name '" << sname << "' found.\n";
      }
      break;
    }
    case 4: {
      int id, qty;
      cout << "Enter Item ID: ";
      cin >> id;
      if (!ht.search(id)) {
        cout << "Item does not exist. Add it first.\n";
        break;
      }
      cout << "Enter Qty to Store: ";
      cin >> qty;
      incomingQueue.push({"STORE", id, qty});
      cout << "Storage request queued.\n";
      break;
    }
    case 5: {
      int id, qty;
      cout << "Enter Item ID: ";
      cin >> id;
      if (!ht.search(id)) {
        cout << "Item does not exist.\n";
        break;
      }
      cout << "Enter Qty to Dispatch: ";
      cin >> qty;
      outgoingQueue.push({"DISPATCH", id, qty});
      cout << "Dispatch request queued.\n";
      break;
    }
    case 6: {
      if (!incomingQueue.empty()) {
        ShipmentRequest req = incomingQueue.front();
        incomingQueue.pop();
        Item *item = ht.search(req.itemID);
        if (item) {
          int oldQty = item->quantity;
          item->quantity += req.qty;
          updateAVLQty(root, req.itemID, item->quantity);
          undoStack.push({"STOCK", req.itemID, oldQty, *item});
          cout << "Processed Storage: Added " << req.qty << " units of "
               << item->name << ".\n";
        }
      } else if (!outgoingQueue.empty()) {
        ShipmentRequest req = outgoingQueue.front();
        Item *item = ht.search(req.itemID);
        if (item && item->quantity >= req.qty) {
          outgoingQueue.pop();
          int oldQty = item->quantity;
          item->quantity -= req.qty;
          updateAVLQty(root, req.itemID, item->quantity);
          undoStack.push({"STOCK", req.itemID, oldQty, *item});
          cout << "Processed Dispatch: Dispatched " << req.qty << " units of "
               << item->name << ".\n";
        } else {
          cout << "Insufficient stock to process dispatch for ID " << req.itemID
               << ".\n";
        }
      } else {
        cout << "No requests pending in queues.\n";
      }
      break;
    }
    case 7: {
      if (undoStack.empty()) {
        cout << "Nothing to undo.\n";
        break;
      }
      UndoAction action = undoStack.top();
      undoStack.pop();
      if (action.type == "NEW") {
        ht.remove(action.itemID);
        root = deleteAVL(root, action.itemID);
        cout << "Undo successful: Removed item ID " << action.itemID << ".\n";
      } else if (action.type == "STOCK") {
        Item *item = ht.search(action.itemID);
        if (item) {
          item->quantity = action.qtyVal;
          updateAVLQty(root, action.itemID, action.qtyVal);
          cout << "Undo successful: Restored quantity of ID " << action.itemID
               << " to " << action.qtyVal << ".\n";
        }
      }
      break;
    }
    case 8: {
      vector<Item> allItems;
      for (int i = 0; i < 10; i++) {
        for (auto &it : ht.buckets[i])
          allItems.push_back(it);
      }
      int totalStock = 0;
      cout << "\n--- Low Stock List (< 10 units) ---\n";
      for (auto &item : allItems) {
        totalStock += item.quantity;
        if (item.quantity < 10) {
          cout << "  * ID " << item.itemID << " | " << item.name
               << " | Qty: " << item.quantity << "\n";
        }
      }
      cout << "Total items: " << allItems.size()
           << " | Total Stock units: " << totalStock << "\n";

      // Custom quick sort for fast moving items
      if (!allItems.empty()) {
        quickSort(allItems, 0, allItems.size() - 1);
        cout << "--- Fast Moving Items (High to Low Demand) ---\n";
        for (auto &item : allItems) {
          cout << "  * Name: " << item.name
               << " | Demand Score: " << item.demandRate << "\n";
        }
      }
      break;
    }
    case 9: {
      int startNode, navType;
      cout << "Starting Node ID (0-4): ";
      cin >> startNode;
      cout << "1. BFS Tour\n2. DFS Tour\nChoice: ";
      cin >> navType;
      if (navType == 1)
        runBFS(startNode);
      else
        runDFS(startNode);
      break;
    }
    case 10: {
      int src, dest;
      cout << "Enter Source Node ID (0-4): ";
      cin >> src;
      cout << "Enter Destination Node ID (0-4): ";
      cin >> dest;
      runDijkstra(src, dest);
      break;
    }
    }
  } while (choice != 11);

  return 0;
}
