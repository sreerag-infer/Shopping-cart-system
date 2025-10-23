#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct Product {
    int product_id;
    char name[50];
    int quantity;
    float price;
    struct Product *next;
};

struct Product *head = NULL;
const char *filename = "cart.txt";

void removeNewline(char *str) {
    size_t len = strlen(str);
    if (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[len - 1] = '\0';
        if (len > 1 && str[len - 2] == '\r') str[len - 2] = '\0';
    }
}

/* Save cart to file in CSV: id,name,qty,price\n */
void saveCartToFile() {
    FILE *fp = fopen(filename, "w");
    if (!fp) {
        printf("Error opening file for writing!\n");
        return;
    }
    struct Product *temp = head;
    while (temp != NULL) {
        /* If name contains comma it will break parsing; avoid commas in name. */
        fprintf(fp, "%d,%s,%d,%.2f\n", temp->product_id, temp->name, temp->quantity, temp->price);
        temp = temp->next;
    }
    fclose(fp);
}

/* Robust loader: read file line-by-line and parse with sscanf */
void loadCartFromFile() {
    FILE *fp = fopen(filename, "r");
    if (!fp) return; /* no saved cart yet */

    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        removeNewline(line);
        if (line[0] == '\0') continue; /* skip empty lines */

        int id, qty;
        float price;
        char name[50];

        /* Expect format: id,name,qty,price
           name may contain spaces but must not contain commas.
        */
        if (sscanf(line, "%d,%49[^,],%d,%f", &id, name, &qty, &price) != 4) {
            /* malformed line; skip it */
            continue;
        }

        /* allocate and append node */
        struct Product *newProduct = (struct Product*)malloc(sizeof(struct Product));
        if (!newProduct) {
            printf("Memory allocation failed while loading file.\n");
            break;
        }
        newProduct->product_id = id;
        strncpy(newProduct->name, name, sizeof(newProduct->name));
        newProduct->name[sizeof(newProduct->name)-1] = '\0';
        newProduct->quantity = qty;
        newProduct->price = price;
        newProduct->next = NULL;

        if (head == NULL) {
            head = newProduct;
        } else {
            struct Product *t = head;
            while (t->next != NULL) t = t->next;
            t->next = newProduct;
        }
    }
    fclose(fp);
}

/* check if product ID exists */
int productExists(int id) {
    struct Product *t = head;
    while (t != NULL) {
        if (t->product_id == id) return 1;
        t = t->next;
    }
    return 0;
}

/* add product (name with spaces allowed) */
void addProduct() {
    struct Product *newProduct = (struct Product*)malloc(sizeof(struct Product));
    if (!newProduct) {
        printf("Memory allocation failed.\n");
        return;
    }

    printf("Enter Product ID: ");
    if (scanf("%d", &newProduct->product_id) != 1) {
        printf("Invalid ID.\n");
        while (getchar() != '\n'); /* flush */
        free(newProduct);
        return;
    }
    getchar(); /* consume newline */

    if (productExists(newProduct->product_id)) {
        printf("Product ID already exists! Try updating quantity instead.\n");
        free(newProduct);
        return;
    }

    printf("Enter Product Name (no commas): ");
    if (!fgets(newProduct->name, sizeof(newProduct->name), stdin)) {
        printf("Input error.\n");
        free(newProduct);
        return;
    }
    removeNewline(newProduct->name);

    printf("Enter Quantity: ");
    if (scanf("%d", &newProduct->quantity) != 1) {
        printf("Invalid quantity.\n");
        while (getchar() != '\n');
        free(newProduct);
        return;
    }

    printf("Enter Price per unit: ");
    if (scanf("%f", &newProduct->price) != 1) {
        printf("Invalid price.\n");
        while (getchar() != '\n');
        free(newProduct);
        return;
    }
    getchar(); /* clear newline after price */

    newProduct->next = NULL;

    if (head == NULL) head = newProduct;
    else {
        struct Product *t = head;
        while (t->next != NULL) t = t->next;
        t->next = newProduct;
    }

    saveCartToFile();
    printf("Product added successfully!\n");
}

/* remove product by id */
void removeProduct() {
    if (head == NULL) {
        printf("Cart is empty!\n");
        return;
    }
    int id;
    printf("Enter Product ID to remove: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        while (getchar() != '\n');
        return;
    }
    getchar();

    struct Product *t = head, *prev = NULL;
    while (t != NULL && t->product_id != id) {
        prev = t;
        t = t->next;
    }
    if (t == NULL) {
        printf("Product not found!\n");
        return;
    }
    if (prev == NULL) head = t->next;
    else prev->next = t->next;
    free(t);
    saveCartToFile();
    printf("Product removed successfully!\n");
}

/* display cart with subtotal and total */
void displayCart() {
    if (head == NULL) {
        printf("Cart is empty!\n");
        return;
    }
    struct Product *t = head;
    double total = 0.0;
    printf("\n--- Shopping Cart ---\n");
    printf("%-6s %-20s %-10s %-12s %-12s\n", "ID", "Name", "Quantity", "Price/unit", "Subtotal");
    printf("-----------------------------------------------------------------\n");
    while (t != NULL) {
        double subtotal = (double)t->quantity * t->price;
        printf("%-6d %-20s %-10d %-12.2f %-12.2f\n",
               t->product_id, t->name, t->quantity, t->price, subtotal);
        total += subtotal;
        t = t->next;
    }
    printf("-----------------------------------------------------------------\n");
    printf("Total Bill: %.2f\n", total);
}

/* compute total only */
void computeTotal() {
    struct Product *t = head;
    double total = 0.0;
    while (t != NULL) {
        total += (double)t->quantity * t->price;
        t = t->next;
    }
    printf("Total Bill: %.2f\n", total);
}

/* update quantity */
void updateQuantity() {
    if (head == NULL) {
        printf("Cart is empty!\n");
        return;
    }
    int id, newQty;
    printf("Enter Product ID to update: ");
    if (scanf("%d", &id) != 1) {
        printf("Invalid ID.\n");
        while (getchar() != '\n');
        return;
    }
    getchar();

    struct Product *t = head;
    while (t != NULL && t->product_id != id) t = t->next;
    if (t == NULL) {
        printf("Product not found!\n");
        return;
    }
    printf("Enter new quantity: ");
    if (scanf("%d", &newQty) != 1) {
        printf("Invalid quantity.\n");
        while (getchar() != '\n');
        return;
    }
    getchar();
    t->quantity = newQty;
    saveCartToFile();
    printf("Quantity updated successfully!\n");
}

int main() {
    loadCartFromFile();
    int choice;
    do {
        printf("\n--- Shopping Cart System ---\n");
        printf("1. Add Product\n");
        printf("2. Remove Product\n");
        printf("3. Display Cart\n");
        printf("4. Compute Total\n");
        printf("5. Update Quantity\n");
        printf("6. Exit\n");
        printf("Enter your choice: ");
        if (scanf("%d", &choice) != 1) {
            printf("Invalid input. Try again.\n");
            while (getchar() != '\n'); /* flush */
            continue;
        }
        getchar(); /* clear newline */

        switch (choice) {
            case 1: addProduct(); break;
            case 2: removeProduct(); break;
            case 3: displayCart(); break;
            case 4: computeTotal(); break;
            case 5: updateQuantity(); break;
            case 6: printf("Exiting... Thank you!\n"); break;
            default: printf("Invalid choice!\n");
        }
    } while (choice != 6);

    /* free memory */
    struct Product *p;
    while (head != NULL) {
        p = head;
        head = head->next;
        free(p);
    }
    return 0;
}

