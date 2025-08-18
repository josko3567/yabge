#include <stdio.h>
#include <string.h>
#include "../module/common/ya_ll.h"

struct my_data {

    int i, j;

};

YA_LL_DEFINE_FULL(data, struct my_data);

int main() {

    struct ya_ll_data_st *head = ya_ll_data_spawn_node(
        (struct my_data) {
            .i = 0,
            .j = 0
        }
    );
    ya_ll_data_spawn_and_append_after_node(head, (struct my_data) {
        .i = 1,
        .j = 1
    });
    ya_ll_data_spawn_and_append_after_node(head, (struct my_data) {
        .i = 2,
        .j = 2
    });
    ya_ll_data_spawn_and_append_after_node(head, (struct my_data) {
        .i = 3,
        .j = 3
    });
    ya_ll_data_spawn_and_append_after_tail(head, (struct my_data) {
        .i = 4,
        .j = 4
    });
    ya_ll_data_spawn_and_append_after_tail(head, (struct my_data) {
        .i = 5,
        .j = 5
    });
    ya_ll_data_spawn_and_append_after_node(head, (struct my_data) {
        .i = 6,
        .j = 6
    });
    ya_ll_data_spawn_and_append_after_node(head, (struct my_data) {
        .i = 7,
        .j = 7
    });
    ya_ll_data_destroy_node(head->next->next, head->next);
    ya_ll_data_destroy_node(head->next->next, head->next);
    ya_ll_data_destroy_list(&head);


    return 1;
    // __auto_type data = (struct my_data){.i = 0, .j = 0};
    // struct ya_ll_data_st *x  = ({
    //   typeof(x) node = (typeof(x))calloc(1, sizeof(typeof(x)));
    //   if (node != nullptr) {
    //     memcpy ( & ( ( ( node ) -> data ) ) , & data , sizeof ( typeof ( ( node ) -> data ) ) );
    //   }
    //   node;
    // });
    // struct ya_ll_data_st *x = YA_LL_SPAWN_NODE(typeof(x), data);

}
