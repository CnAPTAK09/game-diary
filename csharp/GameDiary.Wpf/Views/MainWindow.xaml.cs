using System.Windows;

namespace GameDiary.Views;

public partial class MainWindow : Window
{
    public MainWindow()
    {
        InitializeComponent();
        SourceInitialized += (_, _) => WindowTheme.ApplyDarkTitleBar(this);
    }
}
