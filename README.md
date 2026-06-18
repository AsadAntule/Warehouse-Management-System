# Warehouse Management System (WMS)

A console-based **Warehouse Management System (WMS)** built in **C++** using fundamental **Data Structures and Algorithms (DSA)**. This project is designed to simulate modern logistics warehouse operations including real-time inventory tracking, sequential order queue processing, navigation routing, and transaction rollback recovery.

---

## 🚀 Key Features & DSA Mapping

The system relies on 8 core DSA concepts to manage warehouse tasks:

| Menu Option | Feature | Under-the-hood DSA | Why it is used | Time Complexity |
| :--- | :--- | :--- | :--- | :--- |
| **1** | **Add Item** | AVL Tree & Hash Table | Inserts item records into a balanced tree and hash map for optimal search. | $O(\log N)$ (AVL) / $O(1)$ (Hash) |
| **2** | **Update Stock** | Hash Table Lookup | Instantly updates stock counts by barcode/ID. | $O(1)$ average |
| **3** | **Search Item** | Searching Algorithms | Offers Hash lookup $O(1)$, AVL Tree search $O(\log N)$, Binary Search $O(\log N)$, and Name search (Linear) $O(N)$. | Mixed |
| **4 & 5** | **Queue requests** | FIFO Queue (`std::queue`) | Queues incoming storage and outgoing dispatch requests sequentially. | $O(1)$ |
| **6** | **Process Request**| FIFO Processing | Processes queued shipments fairly (First-In, First-Out). | $O(1)$ |
| **7** | **Undo Action** | Stack (`std::stack`) | Reverts the last stock update or item insertion. | $O(1)$ |
| **8** | **Show Dashboard** | Quick Sort | Sorts and lists fast-moving inventory items by demand rating. | $O(N \log N)$ average |
| **9** | **Map Navigation** | BFS & DFS | Explores all physical zones in the warehouse graph. | $O(V + E)$ |
| **10** | **Shortest Path** | Dijkstra's Algorithm | Computes the shortest travel path between two zones. | $O(V^2)$ (Adjacency Matrix) |

---

## 🛠️ Menu Structure & Concept Guide

Here is a breakdown of what every menu option does in the system:

1. **Add Item to Inventory**: Registers a new product. Inputs ID (unique barcode), Name, Quantity, Demand Rate (0.0 to 10.0), and physical location coordinates (Zone, Rack, Aisle, Bin, and physical layout Node). Under the hood, this inserts the item into both the balanced **AVL Tree** and the **Hash Table**.
2. **Update Stock Quantity**: Finds an existing item by ID using the **Hash Table** and updates its count. The system registers the old stock quantity in the **Undo Stack** in case of rollback.
3. **Search Item**: Offers multiple search modes:
   * **Hash Table Search**: High-speed lookup ($O(1)$).
   * **AVL Tree Search**: Logarithmic balanced lookup ($O(\log N)$).
   * **Binary Search**: Sorts items by ID first and splits the search range repeatedly ($O(\log N)$).
   * **Linear Search**: Checks items sequentially by name ($O(N)$).
4. **Add Storage Request**: Enqueues an incoming order to add stock to a specific item. Uses a FIFO **Incoming Queue**.
5. **Add Dispatch Request**: Enqueues an outgoing order to ship a specific item. Uses a FIFO **Outgoing Queue**.
6. **Process Next Request**: Pops the oldest request from the queues (gives priority to storage incoming queue first) and adjusts inventory stock levels.
7. **Undo Last Action**: Uses a **LIFO Stack** to rollback the most recent action (e.g., if you accidentally processed a shipment or manually entered wrong quantities, it restores the previous stock count).
8. **Show Dashboard**: Displays critical statistics (total inventory, low-stock warning thresholds below 10 units) and prints a list of fast-moving products sorted using a custom **Quick Sort** algorithm based on demand score.
9. **Warehouse Navigation**: Performs **BFS (Breadth-First Search)** or **DFS (Depth-First Search)** tours starting at any designated physical node (0 to 4) to trace reachable paths.
10. **Shortest Path Route**: Computes the shortest physical distance between two zones using **Dijkstra's Algorithm** on a weighted physical graph and prints the exact path route (e.g. `Loading Dock -> Aisle B -> Dispatch Zone`).
11. **Exit**: Terminates the program safely.

---

## 🗺️ Physical Warehouse Map (Graph Representation)

The warehouse physical floor is modeled as a weighted graph consisting of 5 main zones connected by walkways:

```text
       [1] Aisle A (Electronics) ----- (12m) ----- [3] Aisle C (Groceries)
      /      |                                        |
   (10m)    (5m)                                     (6m)
    /        |                                        |
[0] Loading  |                                     [4] Dispatch Zone
   \        |                                        |
   (15m)    |                                        |
      \      |                                       /
       [2] Aisle B (Apparel) --------- (8m) --------/
```

- **Node 0**: Loading Dock
- **Node 1**: Aisle A (Electronics)
- **Node 2**: Aisle B (Apparel)
- **Node 3**: Aisle C (Groceries)
- **Node 4**: Dispatch Zone

---

## 💻 How to Compile and Run

Make sure you have a standard C++ compiler installed (supporting C++11 or higher).

### 1. Compile the code
Open your terminal and run:
```bash
g++ -std=c++17 main.cpp -o wms_app
```

### 2. Run the executable
```bash
./wms_app
```

---

## 📈 Sample Console Run

### Dijkstra's Shortest Path Calculation
```text
Enter Source Node ID (0-4): 0
Enter Destination Node ID (0-4): 4

Shortest Distance: 23 meters
Optimal Path: Loading Dock -> Aisle B (Apparel) -> Dispatch Zone
```

### Dashboard Demand Analysis (Quick Sorted)
```text
--- Low Stock List (< 10 units) ---
  * ID 99 | Keyboard | Qty: 5

Total items: 3 | Total Stock units: 175
--- Fast Moving Items (High to Low Demand) ---
  * Name: Laptop | Demand Score: 9.2
  * Name: Mouse | Demand Score: 8.5
  * Name: Keyboard | Demand Score: 4.3
```
