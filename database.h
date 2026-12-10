#ifndef DATABASE_H
#define DATABASE_H

#include<stdio.h>
#include<string.h>
#include<stdlib.h>

#define WORD_SIZE 256
typedef enum
{
    SUCCESS,
    FAILURE,
    DUPLICATE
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

typedef struct head
{
    F_name_node *f_head;
    M_node *m_head;
    S_node *s_head;
}heads;

Status file_validation(char *f_name,F_name_node **f_head);
void display_comerror(char *error);
void display_warning(char *warn,char *f_name);


#endif