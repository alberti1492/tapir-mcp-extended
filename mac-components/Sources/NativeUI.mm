#import <AppKit/AppKit.h>
#include "Components.hpp"

static bool componentSelected=false;
static bool modelWindow=false;
static id keyMonitor=nil;
static id contextMonitor=nil;

@interface VCPanelController : NSObject <NSTableViewDataSource,NSTableViewDelegate,NSMenuDelegate>
@property(nonatomic,strong) NSPanel* panel;
@property(nonatomic,strong) NSTableView* table;
@property(nonatomic,strong) NSTextField* status;
@property(nonatomic,strong) NSArray<NSDictionary*>* rows;
- (void) build;
- (void) create:(id)sender;
- (void) place:(id)sender;
- (void) unique:(id)sender;
- (void) explode:(id)sender;
- (void) edit:(id)sender;
- (void) commit:(id)sender;
- (void) cancel:(id)sender;
- (void) select:(id)sender;
- (void) refresh:(id)sender;
- (void) show:(id)sender;
@end
static VCPanelController* controller=nil;
static NSString* Str(const std::string& s) {return [[NSString alloc]initWithBytes:s.data() length:s.size() encoding:NSUTF8StringEncoding]?:@"";}
static std::string Text(NSString* s){return s?std::string(s.UTF8String):std::string();}

@implementation VCPanelController
- (void) build {
 if(self.panel)return;
 if(!self.rows)self.rows=@[];
 self.panel=[[NSPanel alloc]initWithContentRect:NSMakeRect(100,140,560,440)
  styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskResizable|NSWindowStyleMaskUtilityWindow
  backing:NSBackingStoreBuffered defer:NO];
 self.panel.title=@"Komponenten · Prototyp 0.1";
 self.panel.hidesOnDeactivate=YES;self.panel.releasedWhenClosed=NO;
 self.panel.minSize=NSMakeSize(560,380);
 NSView* content=self.panel.contentView;
 NSScrollView* scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(12,128,536,300)];
 scroll.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;scroll.hasVerticalScroller=YES;
 self.table=[[NSTableView alloc]initWithFrame:scroll.bounds];
 for(NSString* name in @[@"name",@"detail"]) {
  NSTableColumn* column=[[NSTableColumn alloc]initWithIdentifier:name];
  column.title=[name isEqualToString:@"name"]?@"Definition / Instanz":@"Anzahl / Position";
  column.width=[name isEqualToString:@"name"]?240:280;
  [self.table addTableColumn:column];
 }
 self.table.dataSource=self;self.table.delegate=self;self.table.target=self;self.table.doubleAction=@selector(select:);
 self.table.rowHeight=23;scroll.documentView=self.table;[content addSubview:scroll];
 NSArray* titles=@[@"Neu ⌘K",@"Platzieren",@"Auswählen",@"Aktualisieren",@"Bearbeiten",@"Übernehmen",@"Verwerfen"];
 SEL selectors[]={@selector(create:),@selector(place:),@selector(select:),@selector(refresh:),@selector(edit:),@selector(commit:),@selector(cancel:)};
 for(NSUInteger i=0;i<titles.count;++i) {
  const CGFloat x=12+(i<4?i:i-4)*134;const CGFloat y=i<4?92:56;
  NSButton* b=[NSButton buttonWithTitle:titles[i] target:self action:selectors[i]];
  b.frame=NSMakeRect(x,y,130,28);b.autoresizingMask=NSViewMaxYMargin;[content addSubview:b];
 }
 self.status=[NSTextField wrappingLabelWithString:@"Auswahl → ⌘K → Einfügepunkt anklicken"];
 self.status.frame=NSMakeRect(16,7,528,42);self.status.font=[NSFont systemFontOfSize:11];
 self.status.autoresizingMask=NSViewWidthSizable|NSViewMaxYMargin;[content addSubview:self.status];
 NSMenu* menu=[[NSMenu alloc]initWithTitle:@"Komponenten"];
 NSArray* labels=@[@"Auswählen",@"Einzigartig machen",@"Auflösen",@"Bearbeiten"];
 SEL actions[]={@selector(select:),@selector(unique:),@selector(explode:),@selector(edit:)};
 for(NSUInteger i=0;i<labels.count;++i){NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:labels[i] action:actions[i] keyEquivalent:@""];item.target=self;[menu addItem:item];}
 self.table.menu=menu;menu.delegate=self;
}
- (void)menuWillOpen:(NSMenu*)menu {
 if(menu==self.table.menu&&self.table.clickedRow>=0)
  [self.table selectRowIndexes:[NSIndexSet indexSetWithIndex:(NSUInteger)self.table.clickedRow] byExtendingSelection:NO];
}
- (NSInteger)numberOfRowsInTableView:(NSTableView*)view {(void)view;return (NSInteger)self.rows.count;}
- (id)tableView:(NSTableView*)view objectValueForTableColumn:(NSTableColumn*)column row:(NSInteger)row {
 (void)view;if(row<0||row>=(NSInteger)self.rows.count)return @"";return self.rows[(NSUInteger)row][column.identifier];
}
- (NSDictionary*) current {
 NSInteger row=self.table.selectedRow>=0?self.table.selectedRow:self.table.clickedRow;
 if(row<0||row>=(NSInteger)self.rows.count)return nil;return self.rows[(NSUInteger)row];
}
- (void) create:(id)sender {
 (void)sender;
 NSAlert* alert=[[NSAlert alloc]init];alert.messageText=@"Komponente erstellen";
 alert.informativeText=@"Auswahl zusammenfassen. Danach den Einfügepunkt direkt im Modell anklicken.";
 [alert addButtonWithTitle:@"Erstellen"];[alert addButtonWithTitle:@"Abbrechen"];
 NSTextField* field=[[NSTextField alloc]initWithFrame:NSMakeRect(0,0,320,25)];field.stringValue=@"Komponente";alert.accessoryView=field;
 [alert.window setInitialFirstResponder:field];
 if([alert runModal]!=NSAlertFirstButtonReturn)return;
 VC::Queue({VC::Action::Create,{},Text(field.stringValue)});
}
- (void) place:(id)sender {(void)sender;auto id=Text([self current][@"definitionId"]);if(!id.empty())VC::Queue({VC::Action::Place,id,{}});}
- (void) select:(id)sender {(void)sender;NSDictionary* row=[self current];NSString* id=[row[@"instanceId"] length]?row[@"instanceId"]:row[@"definitionId"];if(id.length)VC::Queue({VC::Action::Select,Text(id),{}});}
- (std::string) instanceFor:(id)sender {
 if(!sender)return {};
 if([sender isKindOfClass:[NSMenuItem class]] && [[sender representedObject] isEqual:@"viewport"])return {};
 return Text([self current][@"instanceId"]);
}
- (void) unique:(id)sender {
 auto id=[self instanceFor:sender];
 const bool viewport=!sender || ([sender isKindOfClass:[NSMenuItem class]] && [[sender representedObject] isEqual:@"viewport"]);
 if(!viewport && id.empty()){VC::ShowMessage("Bitte eine platzierte Instanz in der Liste auswaehlen.",true);return;}
 VC::Queue({VC::Action::Unique,id,{}});
}
- (void) explode:(id)sender {
 auto id=[self instanceFor:sender];
 const bool viewport=!sender || ([sender isKindOfClass:[NSMenuItem class]] && [[sender representedObject] isEqual:@"viewport"]);
 if(!viewport && id.empty()){VC::ShowMessage("Bitte eine platzierte Instanz in der Liste auswaehlen.",true);return;}
 VC::Queue({VC::Action::Explode,id,{}});
}
- (void) edit:(id)sender {
 auto id=[self instanceFor:sender];
 const bool viewport=!sender || ([sender isKindOfClass:[NSMenuItem class]] && [[sender representedObject] isEqual:@"viewport"]);
 if(!viewport && id.empty()){VC::ShowMessage("Bitte eine platzierte Instanz in der Liste auswaehlen.",true);return;}
 VC::Queue({VC::Action::BeginEdit,id,{}});
}
- (void) commit:(id)sender {
 (void)sender;NSAlert* alert=[[NSAlert alloc]init];alert.messageText=@"Definition für alle Instanzen übernehmen?";
 alert.informativeText=@"Die Quelldatei und die abhängigen Komponenten werden aktualisiert. Diese globale Definition ist nicht mit Archicads Rückgängig rücksetzbar. Eine Sicherung der vorherigen Moduldatei bleibt erhalten.";
 [alert addButtonWithTitle:@"Übernehmen"];[alert addButtonWithTitle:@"Abbrechen"];
 if([alert runModal]==NSAlertFirstButtonReturn)VC::Queue({VC::Action::CommitEdit,{},{}});
}
- (void) cancel:(id)sender {(void)sender;VC::Queue({VC::Action::CancelEdit,{},{}});}
- (void) refresh:(id)sender {(void)sender;VC::Queue({VC::Action::Refresh,{},{}});}
- (void) show:(id)sender {(void)sender;VC::Queue({VC::Action::List,{},{}});}
@end

namespace VC {
void DisplayLibrary(const std::vector<Row>& rows,const std::string& status,bool show) {
 if(!controller)controller=[[VCPanelController alloc]init];
 if(!show||!rows.empty()||!status.empty()) {
  NSMutableArray* items=[NSMutableArray arrayWithCapacity:rows.size()];
  for(const auto& row:rows)[items addObject:@{@"definitionId":Str(row.definitionId),@"instanceId":Str(row.instanceId),@"name":Str(row.name),@"detail":Str(row.detail)}];
  controller.rows=items;if(controller.panel){controller.status.stringValue=Str(status);[controller.table reloadData];}
 }
 if(show){[controller build];[controller.table reloadData];[controller.panel makeKeyAndOrderFront:nil];}
}
void SelectionState(bool selected,bool model){componentSelected=selected;modelWindow=model;}
void ShowMessage(const std::string& text,bool error) {
 NSAlert* alert=[[NSAlert alloc]init];alert.messageText=error?@"Komponenten – Vorgang nicht abgeschlossen":@"Komponenten";
 alert.informativeText=Str(text);[alert addButtonWithTitle:@"OK"];[alert runModal];
}
void InstallNativeUI() {
 controller=[[VCPanelController alloc]init];
 keyMonitor=[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskKeyDown handler:^NSEvent*(NSEvent* e){
  const auto flags=e.modifierFlags&NSEventModifierFlagDeviceIndependentFlagsMask;
  if(flags!=NSEventModifierFlagCommand||![e.charactersIgnoringModifiers.lowercaseString isEqualToString:@"k"]||!modelWindow||NSApp.modalWindow||e.window!=NSApp.mainWindow)return e;
  if([e.window.firstResponder isKindOfClass:[NSTextView class]])return e;
  [controller create:nil];return nil;
 }];
 contextMonitor=[NSEvent addLocalMonitorForEventsMatchingMask:NSEventMaskRightMouseDown handler:^NSEvent*(NSEvent* e){
  if(!componentSelected||!modelWindow||NSApp.modalWindow||e.window!=NSApp.mainWindow||(e.modifierFlags&NSEventModifierFlagShift))return e;
  NSMenu* menu=[[NSMenu alloc]initWithTitle:@"Komponente"];
  NSArray* titles=@[@"Komponente bearbeiten",@"Einzigartig machen",@"Auflösen",@"Komponentenliste"];
  SEL actions[]={@selector(edit:),@selector(unique:),@selector(explode:),@selector(show:)};
  for(NSUInteger i=0;i<titles.count;++i){NSMenuItem* item=[[NSMenuItem alloc]initWithTitle:titles[i] action:actions[i] keyEquivalent:@""];item.target=controller;item.tag=414;[menu addItem:item];}
  // Context actions intentionally use the current MODEL selection, not the
  // last table row. Mark the menu so instanceFor does not use table state.
  for(NSMenuItem* item in menu.itemArray)item.representedObject=@"viewport";
  [NSMenu popUpContextMenu:menu withEvent:e forView:e.window.contentView];return nil;
 }];
}
void RemoveNativeUI(){if(keyMonitor)[NSEvent removeMonitor:keyMonitor];if(contextMonitor)[NSEvent removeMonitor:contextMonitor];keyMonitor=nil;contextMonitor=nil;[controller.panel close];controller=nil;}
}
