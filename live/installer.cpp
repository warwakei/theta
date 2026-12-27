#include <gtk/gtk.h>
#include <pwd.h>
#include <gio/gunixinputstream.h>
#include <unistd.h>
#include <signal.h>
#include <string>
#include <sstream>
#include <fstream>
#include <vector>
#include <map>
#include <algorithm>

using std::string;
static GtkWidget *window, *stack, *next_btn, *back_btn, *notice, *desktop, *target,
    *user, *password, *repeat, *review, *erase, *progress, *status, *detail, *heading;
static const char *titles[] = {"Choose your desktop", "Optional software", "Installation target",
                               "Administrator account", "Review changes", "Installing Theta"};
static int step;
static bool busy;
static string device, identity, apps, logfile, confirmation, description;
static GtkWidget *size_row, *size_input, *target_help;
struct Gap { int maximum, boot; };
static std::map<string,Gap> gaps;
static bool creating;
static std::vector<std::pair<string, GtkWidget*>> options;

static GtkWidget *add(GtkWidget *box, GtkWidget *item, bool expand=false) {
    gtk_box_pack_start(GTK_BOX(box), item, expand, expand, 0);
    return item;
}
static GtkWidget *label(GtkWidget *box, const char *s) {
    auto l = add(box, gtk_label_new(s));
    gtk_label_set_xalign(GTK_LABEL(l), 0);
    gtk_label_set_line_wrap(GTK_LABEL(l), true);
    gtk_label_set_max_width_chars(GTK_LABEL(l), 65);
    return l;
}
static void set(GtkWidget *l, const string &s) { gtk_label_set_text(GTK_LABEL(l), s.c_str()); }
static GtkWidget *entry(GtkWidget *box, const char *hint, bool secret=false) {
    auto e = add(box, gtk_entry_new());
    gtk_entry_set_placeholder_text(GTK_ENTRY(e), hint);
    gtk_entry_set_visibility(GTK_ENTRY(e), !secret);
    gtk_entry_set_activates_default(GTK_ENTRY(e), true);
    return e;
}
static string value(GtkWidget *e) { return gtk_entry_get_text(GTK_ENTRY(e)); }
static const char *selected(GtkWidget *combo) { return gtk_combo_box_get_active_id(GTK_COMBO_BOX(combo)); }

static string query(const char *action, const char *path="") {
    auto p = g_subprocess_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE, nullptr,
                              "sudo", "-n", "./backend", action, path, nullptr);
    if (!p) return {};
    char *out = nullptr;
    string result;
    if (g_subprocess_communicate_utf8(p, nullptr, nullptr, &out, nullptr, nullptr)
        && g_subprocess_get_successful(p)) result = g_strchomp(out);
    g_free(out);
    g_object_unref(p);
    return result;
}
static void target_changed() {
    const char *id=selected(target);
    auto gap=gaps.find(id ? id : "");
    gtk_widget_set_visible(size_row,gap!=gaps.end());
    if (gap!=gaps.end()) {
        auto spin=GTK_SPIN_BUTTON(size_input);
        gtk_spin_button_set_range(spin,24,gap->second.maximum);
        gtk_spin_button_set_value(spin,std::min(50,gap->second.maximum));
        set(target_help,"24–"+std::to_string(gap->second.maximum)+" GiB for Theta, plus "+
            (gap->second.boot==600 ? "600 MiB for a new EFI partition. GRUB will add a firmware boot entry." :
             "602 MiB for boot partitions. GRUB will write to the blank disk’s MBR.")+
            string(" Remaining space stays unallocated."));
    } else if (id) {
        auto row=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(target));
        set(target_help,g_str_has_prefix(row,"Partition") ?
            "The selected partition will be formatted. Its disk’s EFI partition will be reused." :
            "Warning: this option erases every partition on the selected disk.");
        g_free(row);
    } else {
        set(target_help,"Select free space to create a partition. Existing disks require GPT and UEFI. No automatic shrinking. Mounted and USB disks are excluded.");
    }
}
static void refresh() {
    gaps.clear();
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(target));
    std::istringstream lines(query("list"));
    string path, size, model, serial;
    while (getline(lines,path) && getline(lines,size) && getline(lines,model) && getline(lines,serial)) {
        if (model=="Free space" && path.find('@')!=string::npos) {
            gaps[path]={std::stoi(size),std::stoi(serial)};
            string row="Free space   "+path.substr(0,path.find('@'))+"    ·    up to "+size+
                       " GiB    ·    starts at "+path.substr(path.find('@')+1)+" MiB";
            gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(target),path.c_str(),row.c_str());
            continue;
        }
        string row = (model=="Partition" ? "Partition   " : "Entire disk   ") + path +
                     "    ·    " + size + "    ·    " + model + "   " + serial;
        gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(target),path.c_str(),row.c_str());
    }
    target_changed();
}
static void show(int i) {
    step=i;
    set(notice,"");
    set(heading,titles[i]);
    gtk_stack_set_visible_child_name(GTK_STACK(stack), std::to_string(i).c_str());
    gtk_widget_set_visible(back_btn,i>0 && i<5);
    gtk_button_set_label(GTK_BUTTON(next_btn),i==4 ? (creating ? "Create and install" : "Erase and install") : "Continue");
    auto style=gtk_widget_get_style_context(next_btn);
    gtk_style_context_remove_class(style,i==4 ? "suggested-action" : "destructive-action");
    gtk_style_context_add_class(style,i==4 ? "destructive-action" : "suggested-action");
    if (i==2) refresh();
    if (i==4) gtk_entry_set_text(GTK_ENTRY(erase),"");
}
static void finish(bool ok) {
    busy=false;
    bool optional=false;
    std::ifstream log(logfile);
    string line, last;
    while (getline(log,line)) {
        if (line.find("OPTIONAL_FAILED ")==0) optional=true;
        if (!line.empty()) last=line;
    }
    set(heading,ok ? "Theta is installed" : "Installation failed");
    set(status,ok ? "Shut down and remove the live medium before starting Theta." :
        "Check the connection and the installation log before retrying.");
    set(detail,(optional ? "Some optional software failed. " : "") + string("Log: ") + logfile);
    if (!ok) set(notice,last.substr(0,120));
    gtk_button_set_label(GTK_BUTTON(next_btn),"Close");
    gtk_widget_show(next_btn);
}
static void install() {
    show(5);
    busy=true;
    gtk_widget_hide(next_btn);
    auto launcher=g_subprocess_launcher_new(G_SUBPROCESS_FLAGS_STDOUT_PIPE);
    g_subprocess_launcher_set_stderr_file_path(launcher,logfile.c_str());
    int pipefd[2];
    if (pipe(pipefd)) { g_object_unref(launcher); finish(false); return; }
    g_subprocess_launcher_take_stdin_fd(launcher,pipefd[0]);
    auto p=g_subprocess_launcher_spawn(launcher,nullptr,"sudo","-n","./backend","install",
        device.c_str(),identity.c_str(),selected(desktop),value(user).c_str(),apps.c_str(),nullptr);
    g_object_unref(launcher);
    string input=value(password)+"\n";
    if (p && write(pipefd[1],input.data(),input.size())<0) set(notice,"Could not send account details.");
    close(pipefd[1]);
    for (auto e:{password,repeat,erase}) gtk_entry_set_text(GTK_ENTRY(e),"");
    if (!p) { finish(false); return; }
    auto stream=g_subprocess_get_stdout_pipe(p);
    auto channel=g_io_channel_unix_new(g_unix_input_stream_get_fd(G_UNIX_INPUT_STREAM(stream)));
    g_io_add_watch(channel,GIOCondition(G_IO_IN|G_IO_HUP|G_IO_ERR),
        [](GIOChannel *io,GIOCondition,gpointer data)->gboolean {
            char *raw=nullptr;
            if (g_io_channel_read_line(io,&raw,nullptr,nullptr,nullptr)==G_IO_STATUS_NORMAL) {
                string s=g_strchomp(raw);
                g_free(raw);
                if (s.find("# ")==0) set(status,s.substr(2));
                else if (g_regex_match_simple("^[0-9]{1,3}$",s.c_str(),GRegexCompileFlags(0),GRegexMatchFlags(0)))
                    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(progress),std::stoi(s)/100.0);
                return G_SOURCE_CONTINUE;
            }
            auto proc=G_SUBPROCESS(data);
            g_subprocess_wait_check_async(proc,nullptr,[](GObject *obj,GAsyncResult *r,gpointer) {
                finish(g_subprocess_wait_check_finish(G_SUBPROCESS(obj),r,nullptr));
                g_object_unref(obj);
            },nullptr);
            return G_SOURCE_REMOVE;
        },p);
    g_io_channel_unref(channel);
    g_timeout_add_seconds(1,[](gpointer)->gboolean {
        if (!busy) return G_SOURCE_REMOVE;
        std::ifstream log(logfile,std::ios::ate);
        if (log) set(detail,"Installation log   ·   "+std::to_string(long(log.tellg())/1024)+" KiB   ·   "+logfile);
        return G_SOURCE_CONTINUE;
    },nullptr);
}
static void advance() {
    if (busy) return;
    if (step==5) { gtk_main_quit(); return; }
    if (step==1) {
        apps.clear();
        for (auto &item:options) if (gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(item.second)))
            apps+=(apps.empty() ? "" : ",")+item.first;
    }
    if (step==2) {
        if (!selected(target)) return set(notice,"Select an available target first.");
        device=selected(target);
        creating=gaps.count(device)>0;
        confirmation="ERASE "+device;
        if (creating) {
            auto spin=GTK_SPIN_BUTTON(size_input);
            gtk_spin_button_update(spin);
            string amount=std::to_string(gtk_spin_button_get_value_as_int(spin));
            confirmation="CREATE "+device.substr(0,device.find('@'))+" "+amount;
            description="Create "+amount+" GiB ext4 for Theta and "+
                (gaps.at(device).boot==600 ? "600 MiB EFI for GRUB. Add UEFI boot entry." :
                "602 MiB of boot partitions. Install GRUB to the MBR.");
            device+="@"+amount;
        }
        identity=query("identify",device.c_str());
        if (identity.size()!=64) return set(notice,"Target changed. Refresh and select again.");
    }
    if (step==3) {
        string name=value(user);
        if (!g_regex_match_simple("^[a-z][a-z0-9_]{0,30}$",name.c_str(),GRegexCompileFlags(0),GRegexMatchFlags(0))
            || getpwnam(name.c_str())) return set(notice,"Choose an unused lowercase username.");
        if (value(password)!=value(repeat) || gtk_entry_get_text_length(GTK_ENTRY(password))<8)
            return set(notice,"Passwords must match and contain at least 8 characters.");
        auto row=gtk_combo_box_text_get_active_text(GTK_COMBO_BOX_TEXT(target));
        set(review,string(selected(desktop))+"   ·   "+name+"\n"+row+"\n\nSoftware: "+
            (apps.empty() ? "None" : apps)+"\n\n"+
            (creating ? description : g_str_has_prefix(row,"Partition") ? "Only this partition will be formatted. GRUB will be added to the existing EFI partition." :
             "ALL partitions and data on this disk will be permanently erased.")+"\n\nType "+confirmation+" to confirm.");
        g_free(row);
    }
    if (step==4) {
        if (value(erase)!=confirmation) return set(notice,"Enter "+confirmation+" exactly.");
        return install();
    }
    show(step+1);
}

int main(int argc,char **argv) {
    gtk_init(&argc,&argv);
    signal(SIGPIPE,SIG_IGN);
    logfile=string(g_get_user_runtime_dir())+"/theta-install.log";
    g_object_set(gtk_settings_get_default(),"gtk-application-prefer-dark-theme",TRUE,nullptr);
    window=gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(window),"Install Theta");
    gtk_window_set_default_size(GTK_WINDOW(window),720,540);
    g_signal_connect(window,"delete-event",G_CALLBACK(+[](GtkWidget*,GdkEvent*,gpointer)->gboolean {
        if (!busy) gtk_main_quit();
        return TRUE;
    }),nullptr);
    auto box=gtk_box_new(GTK_ORIENTATION_VERTICAL,14);
    gtk_container_add(GTK_CONTAINER(window),box);
    gtk_container_set_border_width(GTK_CONTAINER(box),28);
    label(box,"Θ    T H E T A      /      SETUP");
    heading=label(box,"");
    auto attrs=pango_attr_list_new();
    pango_attr_list_insert(attrs,pango_attr_scale_new(1.8));
    pango_attr_list_insert(attrs,pango_attr_weight_new(PANGO_WEIGHT_BOLD));
    gtk_label_set_attributes(GTK_LABEL(heading),attrs);
    pango_attr_list_unref(attrs);
    stack=add(box,gtk_stack_new(),true);
    gtk_stack_set_transition_type(GTK_STACK(stack),GTK_STACK_TRANSITION_TYPE_SLIDE_LEFT_RIGHT);
    GtkWidget *pages[6];
    for (int i=0;i<6;i++) {
        pages[i]=gtk_box_new(GTK_ORIENTATION_VERTICAL,14);
        gtk_stack_add_named(GTK_STACK(stack),pages[i],std::to_string(i).c_str());
    }
    label(pages[0],"Choose the desktop you’ll use after installation.");
    desktop=add(pages[0],gtk_combo_box_text_new());
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(desktop),"GNOME","GNOME    ·    Wayland, Nautilus and GNOME animations");
    gtk_combo_box_text_append(GTK_COMBO_BOX_TEXT(desktop),"Plasma","KDE Plasma    ·    Dolphin and custom layouts");
    gtk_combo_box_set_active(GTK_COMBO_BOX(desktop),0);
    label(pages[0],"Internet required. Theta checks the Void repositories before erasing data and selects drivers automatically, including nonfree packages.");
    label(pages[1],"Allow 50 GiB for all extras. Items marked * download at first login.");
    auto scroll=add(pages[1],gtk_scrolled_window_new(nullptr,nullptr),true);
    auto list=gtk_box_new(GTK_ORIENTATION_VERTICAL,5);
    gtk_container_add(GTK_CONTAINER(scroll),list);
    auto option=[&](const char *id,const char *name) {
        auto check=add(list,gtk_check_button_new_with_label(name));
        options.emplace_back(id,check);
    };
    option("chrome","Google Chrome");
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(options.front().second),true);
    option("firefox","Firefox"); option("brave","Brave *");
    option("happ","Happ VPN  ·  Includes privileged happd service");
    option("discord","Discord *"); option("ayugram","AyuGram  ·  Community Flatpak *");
    option("wine","Wine"); option("rust","Rust and Cargo");
    for (auto v:{"21","8","17","26"}) option((string("java")+v).c_str(),(string("Java ")+v).c_str());
    option("clang","Clang"); option("gcc","GCC"); option("llvm","LLVM");
    option("python3","Python 3 and pip"); option("python313","Python 3.13 via uv *");
    option("anaconda","Install Anaconda *  ·  I accept the terms at anaconda.com/legal");
    label(pages[2],"Choose free space, an existing Linux partition, or an entire disk.");
    target=add(pages[2],gtk_combo_box_text_new());
    size_row=add(pages[2],gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12));
    label(size_row,"New partition size (GiB)");
    size_input=add(size_row,gtk_spin_button_new_with_range(24,50,1));
    gtk_spin_button_set_numeric(GTK_SPIN_BUTTON(size_input),true);
    gtk_widget_show_all(size_row);
    gtk_widget_set_no_show_all(size_row,true);
    target_help=label(pages[2],"");
    g_signal_connect(target,"changed",G_CALLBACK(target_changed),nullptr);
    auto reload=add(pages[2],gtk_button_new_with_label("Refresh devices"));
    g_signal_connect(reload,"clicked",G_CALLBACK(refresh),nullptr);
    user=entry(pages[3],"Username");
    gtk_entry_set_text(GTK_ENTRY(user),"theta");
    password=entry(pages[3],"Password  ·  At least 8 characters",true);
    repeat=entry(pages[3],"Repeat password",true);
    gtk_entry_set_max_length(GTK_ENTRY(password),256);
    review=label(pages[4],"");
    erase=entry(pages[4],"Confirmation");
    status=label(pages[5],"Starting installer…");
    progress=add(pages[5],gtk_progress_bar_new());
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(progress),true);
    detail=label(pages[5],"");
    label(pages[5],"Keep the computer powered on until installation finishes.");
    notice=label(box,"");
    auto controls=add(box,gtk_box_new(GTK_ORIENTATION_HORIZONTAL,12));
    back_btn=add(controls,gtk_button_new_with_label("Back"));
    add(controls,gtk_label_new(""),true);
    next_btn=add(controls,gtk_button_new_with_label("Continue"));
    gtk_widget_set_can_default(next_btn,true);
    gtk_widget_grab_default(next_btn);
    g_signal_connect(next_btn,"clicked",G_CALLBACK(advance),nullptr);
    g_signal_connect(back_btn,"clicked",G_CALLBACK(+[](){ show(step-1); }),nullptr);
    gtk_widget_show_all(window);
    show(0);
    gtk_main();
}
