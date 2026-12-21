#ifndef DATABASE_H
#define DATABASE_H

#include<stdio.h>
#include<string.h>
#include<stdlib.h>
#include <unistd.h>

#define WORD_SIZE 256
typedef enum
{
    SUCCESS,
    FAILURE,
    DUPLICATE,
    END_OF_FILE
}Status;

typedef struct file
{
    char *f_name;
    struct file *link;
}F_name_node;

typedef struct sub
{
    int word_count;
    char *f_name;
    struct sub *link;
}S_node;

typedef struct main
{
    int file_count;
    char word[WORD_SIZE];
    struct main *mlink;
    struct sub *slink;
}M_node;

typedef struct hash
{
    int index;
    M_node *link;
}Hash_t;

typedef struct 
{
    F_name_node *f_head;
    F_name_node *restored_f_head; // Stores unique malloc'd filenames from backup file
    Hash_t *hash_t;

    char *f_name;
    char *word;
    int index;    
}Database_info;

//file.c fuction
Status file_validation(char *f_name,F_name_node **f_head);
Status update_database(Database_info *database_info);
char *store_filename(Database_info *database_info);
void cleanup_restored_files(Database_info *database_info);
M_node *restore_main_node(void);
S_node *restore_sub_node(void);
Status remove_file_from_list(Database_info *database_info);
Status save_database(Database_info *database_info);
void save_mnode(M_node *m_node,int index,FILE *fptr);
void cleanup_all(Database_info *database_info);
void display_error(char *err,char *f_name);
void display_comerror(char *error);
void display_warning(char *warn,char *f_name);

//database.c fuction
void hash_initialise(Hash_t *hash_t);
Status select_operation(Database_info *database_info);
Status create_database(Database_info *database_info);
Status match_word_create_mnode(Database_info *database_info);
Status match_file_name_create_snode(Database_info *database_info,M_node *m_node);
M_node *create_main_and_sub_node(Database_info *database_info);
S_node *create_sub_node(Database_info *database_info);
Status get_word(char *word,FILE *fptr);
Status display_database(Database_info *database_info);
void display_mnode(M_node *m_node,int index);
void display_snode(S_node *s_node);
Status search_database(Database_info *database_info);
Status cleanup_database(Database_info *database_info);


#endif