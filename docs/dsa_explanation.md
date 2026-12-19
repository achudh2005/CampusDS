# CampusDS – Data Structures & Algorithms (DSA) Explanation

This guide explains the four data structures implemented in **CampusDS** in simple terms for MCA project review and viva preparation.

---

## 1. Singly Linked List (`backend/student/linkedlist.c`)

### What it is
A **Singly Linked List** is a linear collection of nodes where each node stores a `Student` record and a `next` pointer pointing to the next node in memory.

### Why it is used in CampusDS
In **Module 1 (Student Management)**, the number of registered students can grow or shrink dynamically without knowing the total count upfront. A Linked List makes inserting and removing student records in memory flexible without needing to resize or shift a fixed array.

### Operations Implemented
- `list_insert()` — Inserts a new student node at the head of the list.
- `list_find()` — Traverses nodes from `head` to find a student by `student_id`.
- `list_update()` — Finds a node and updates its student details.
- `list_delete()` — Relinks `prev->next` around the target node and frees its memory.
- `list_display()` — Walks through all nodes to print/return every student.

### Time Complexity
- Insert at head: **O(1)** (with duplicate check: **O(n)**)
- Traverse / Display all students: **O(n)**
- Search / Update / Delete by ID: **O(n)**

---

## 2. Hash Table with Separate Chaining (`backend/student/hashtable.c`)

### What it is
A **Hash Table** stores key-value pairs (`student_id` -> `Student`) in an array of buckets (`HASH_TABLE_SIZE = 101`). A **hash function** (`ht_hash`) converts the string `student_id` (e.g., `"ST001"`) into an integer bucket index between `0` and `100`.

### Collision Handling (Separate Chaining)
Two different student IDs can occasionally produce the same bucket index (a collision). With **Separate Chaining**, each bucket holds a linked list (`HashNode *buckets[101]`). Colliding records are simply chained inside that bucket's list.

### Why it is used in CampusDS
Searching a Linked List for a Student ID takes O(n) time. Using a Hash Table gives **O(1) average-case lookup** when:
- Searching for a student in the Search box (`GET /api/students/search?id=...`).
- Checking for duplicate IDs during registration.
- Validating whether a Student ID exists before creating a Lab Booking or Service Request.

### Time Complexity
- Hash computation: **O(k)** where `k` is the length of `student_id`
- Search / Insert / Update / Delete: **O(1) average**, **O(n) worst case** (if all keys collide into one bucket)

---

## 3. Queue using Linked List (`backend/booking/queue.c`)

### What it is
A **Queue** is a linear data structure that follows **FIFO (First In, First Out)** order. It maintains two pointers:
- `front`: points to the oldest waiting element (next to be processed).
- `rear`: points to the most recently added element.

### Why it is used in CampusDS
In **Module 2 (Lab and Facility Booking)**, students submit lab booking requests. Fair scheduling requires that the **first student to submit a pending request is processed first** (Approve or Reject).

### Operations Implemented
- `enqueue()` — Adds a new pending booking at the `rear` pointer.
- `dequeue()` — Removes the oldest pending booking from the `front` pointer once approved or rejected.
- `peek()` — Views the `front` booking without removing it.
- `isEmpty()` — Checks whether `front == NULL`.
- `displayQueue()` — Traverses from `front` to `rear`.

### Time Complexity
- `enqueue()`: **O(1)**
- `dequeue()`: **O(1)**
- `peek()` / `isEmpty()`: **O(1)**

---

## 4. Priority Queue using Binary Max Heap (`backend/service/priorityqueue.c`)

### What it is
A **Binary Max Heap** is a complete binary tree stored inside an array where every parent node has a higher (or equal) priority than its children:
- Parent of index `i`: `(i - 1) / 2`
- Left child of index `i`: `2 * i + 1`
- Right child of index `i`: `2 * i + 2`

### Priority Comparison Rule
1. Higher priority level comes first: **High (3) > Medium (2) > Low (1)**.
2. If two requests have equal priority, the **older request** (earlier `created_at` timestamp, or smaller `request_id` if submitted within the same second) comes first.

### Why it is used in CampusDS
In **Module 3 (Service Request Management)**, urgent electrical or computer failures (**High** priority) must be handled before minor issues (**Low** priority), even if the Low-priority request was submitted earlier. A Max Heap keeps the highest-priority request at index `0` at all times.

### How Insertion and Extraction Work
- **Insertion (`pq_insert`)**: Place the new request at the end of the array (`size`) and run **`pq_heapify_up()`** to swap upward while it has higher priority than its parent.
- **Extraction (`pq_extract_max`)**: Take the root (`items[0]`), move the last element to `items[0]`, decrement `size`, and run **`pq_heapify_down()`** to swap downward with the highest-priority child until heap order is restored.

### Time Complexity
- `pq_peek()`: **O(1)**
- `pq_insert()`: **O(log n)**
- `pq_extract_max()`: **O(log n)**
- `pq_remove_by_id()`: **O(n)** (linear scan to locate ID + **O(log n)** re-heapify)
