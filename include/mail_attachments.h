#ifndef MAIL_ATTACHMENTS_H
#define MAIL_ATTACHMENTS_H

/*
 * Display the attachment picker.
 * Returns the selected file paths, or zero if cancelled.
 */
int mail_attachments_select(char ***selected_files, int *selected_count);

void mail_attachments_free(char **selected_files, int selected_count);

#endif
