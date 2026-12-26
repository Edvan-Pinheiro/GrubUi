#Requires -RunAsAdministrator
<#
.SYNOPSIS
    GrubUi-Boots — Modern Dark Cyber-Blue WPF USB Installer + Visual Customization Studio (Windows 10/11)
#>

Add-Type -AssemblyName PresentationFramework, PresentationCore, WindowsBase, System.Windows.Forms, System.Drawing

$ScriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$BaseDir = Split-Path -Parent $ScriptDir
if (-not (Test-Path (Join-Path $BaseDir "payload\efi\grubx64_real.efi"))) {
    $Candidate = Join-Path (Split-Path -Parent (Split-Path -Parent $ScriptDir)) "portable_installer"
    if (Test-Path (Join-Path $Candidate "payload\efi\grubx64_real.efi")) { $BaseDir = $Candidate }
}

$IconPath = Join-Path $BaseDir "payload\grubui_boots_icon.png"
if (-not (Test-Path $IconPath)) { $IconPath = Join-Path $BaseDir "payload\autorun.ico" }
$DefaultWpPath = Join-Path $BaseDir "payload\ventoy\theme\grubui_boots\background.png"

[xml]$XAML = @"
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="GrubUi Boots — USB Installer" Height="620" Width="740"
        WindowStartupLocation="CenterScreen" ResizeMode="NoResize"
        Background="#050A14" Foreground="#F8FAFC" FontFamily="Segoe UI">
    <Window.Resources>
        <Style TargetType="Button" x:Key="BtnPrimary">
            <Setter Property="Background" Value="#2563EB"/>
            <Setter Property="Foreground" Value="#FFFFFF"/>
            <Setter Property="FontWeight" Value="Bold"/>
            <Setter Property="FontSize" Value="13"/>
            <Setter Property="Padding" Value="14,10"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="Button">
                        <Border Background="{TemplateBinding Background}" CornerRadius="8" BorderBrush="#3B82F6" BorderThickness="1">
                            <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
                        </Border>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>
        <Style TargetType="Button" x:Key="BtnSecondary">
            <Setter Property="Background" Value="#0F172A"/>
            <Setter Property="Foreground" Value="#38BDF8"/>
            <Setter Property="FontWeight" Value="Bold"/>
            <Setter Property="FontSize" Value="13"/>
            <Setter Property="Padding" Value="14,10"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="Button">
                        <Border Background="{TemplateBinding Background}" CornerRadius="8" BorderBrush="#38BDF8" BorderThickness="1">
                            <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
                        </Border>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>
        <Style TargetType="Button" x:Key="BtnSmall">
            <Setter Property="Background" Value="#0F172A"/>
            <Setter Property="Foreground" Value="#CBD5E1"/>
            <Setter Property="FontSize" Value="12"/>
            <Setter Property="Padding" Value="10,5"/>
            <Setter Property="Cursor" Value="Hand"/>
            <Setter Property="Template">
                <Setter.Value>
                    <ControlTemplate TargetType="Button">
                        <Border Background="{TemplateBinding Background}" CornerRadius="6" BorderBrush="#1E3A5F" BorderThickness="1">
                            <ContentPresenter HorizontalAlignment="Center" VerticalAlignment="Center"/>
                        </Border>
                    </ControlTemplate>
                </Setter.Value>
            </Setter>
        </Style>
    </Window.Resources>
    <Grid Margin="20">
        <Grid.RowDefinitions>
            <RowDefinition Height="Auto"/>
            <RowDefinition Height="*"/>
        </Grid.RowDefinitions>

        <!-- Header -->
        <StackPanel Grid.Row="0" Orientation="Horizontal" Margin="0,0,0,12">
            <Image x:Name="ImgLogo" Width="42" Height="42" Margin="0,0,12,0"/>
            <StackPanel VerticalAlignment="Center">
                <TextBlock Text="GrubUi Boots — USB Installer" FontSize="20" FontWeight="Bold" Foreground="#F8FAFC"/>
                <TextBlock Text="GrubUi Engine + Boots Multiboot (Ventoy 1.1.19 | Any USB Size)" FontSize="12" Foreground="#94A3B8"/>
            </StackPanel>
        </StackPanel>

        <TabControl Grid.Row="1" Background="#050A14" BorderBrush="#1E3A5F" BorderThickness="1">
            <!-- TAB 1: INSTALL -->
            <TabItem Header="Install" Background="#09101E" Foreground="#38BDF8" FontWeight="Bold">
                <Grid Margin="14">
                    <Grid.RowDefinitions>
                        <RowDefinition Height="Auto"/>
                        <RowDefinition Height="Auto"/>
                        <RowDefinition Height="Auto"/>
                        <RowDefinition Height="*"/>
                        <RowDefinition Height="Auto"/>
                    </Grid.RowDefinitions>

                    <Grid Grid.Row="0" Margin="0,0,0,12">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="Auto"/>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="Auto"/>
                        </Grid.ColumnDefinitions>
                        <TextBlock Grid.Column="0" Text="USB Drive:" VerticalAlignment="Center" Margin="0,0,10,0" FontWeight="SemiBold" Foreground="#CBD5E1"/>
                        <ComboBox x:Name="CmbUsb" Grid.Column="1" Height="34" Background="#0D1628" Foreground="#F8FAFC" BorderBrush="#1E3A5F" FontSize="13"/>
                        <Button x:Name="BtnRefresh" Grid.Column="2" Content="Refresh" Width="88" Height="34" Margin="10,0,0,0" Style="{StaticResource BtnSecondary}"/>
                    </Grid>

                    <Grid Grid.Row="1" Margin="0,0,0,12">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="12"/>
                            <ColumnDefinition Width="*"/>
                        </Grid.ColumnDefinitions>
                        <Border Grid.Column="0" Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="14">
                            <StackPanel>
                                <TextBlock Text="Local Package" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,6"/>
                                <TextBlock Text="GrubUi-Boots v2.1 (Ventoy 1.1.19)" FontSize="12" Foreground="#CBD5E1" Margin="0,2"/>
                                <TextBlock Text="Secure Boot: MOK Signed Ready" FontSize="12" Foreground="#CBD5E1" Margin="0,2"/>
                                <TextBlock Text="Plug-and-drop: ISOs work in any folder" FontSize="12" Foreground="#94A3B8" Margin="0,2"/>
                            </StackPanel>
                        </Border>
                        <Border Grid.Column="2" Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="14">
                            <StackPanel>
                                <TextBlock Text="Selected USB Device" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,6"/>
                                <TextBlock x:Name="TxtUsbModel" Text="-" FontSize="12" Foreground="#CBD5E1" Margin="0,2"/>
                                <TextBlock x:Name="TxtUsbPart" Text="-" FontSize="12" Foreground="#CBD5E1" Margin="0,2"/>
                                <TextBlock x:Name="TxtUsbSerial" Text="-" FontSize="12" Foreground="#94A3B8" Margin="0,2"/>
                            </StackPanel>
                        </Border>
                    </Grid>

                    <Expander Grid.Row="2" Header="Advanced Options (GPT/MBR, Filesystem, Secure Boot)" Foreground="#CBD5E1" Margin="0,0,0,12">
                        <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="8" Padding="12" Margin="0,6,0,0">
                            <StackPanel Orientation="Horizontal">
                                <TextBlock Text="Partition:" VerticalAlignment="Center" Margin="0,0,8,0" Foreground="#CBD5E1"/>
                                <ComboBox x:Name="CmbPart" Width="125" Height="28" SelectedIndex="0" Margin="0,0,18,0">
                                    <ComboBoxItem Content="GPT (UEFI)" Tag="GPT"/>
                                    <ComboBoxItem Content="MBR (BIOS)" Tag="MBR"/>
                                </ComboBox>
                                <TextBlock Text="Filesystem:" VerticalAlignment="Center" Margin="0,0,8,0" Foreground="#CBD5E1"/>
                                <ComboBox x:Name="CmbFs" Width="110" Height="28" SelectedIndex="0" Margin="0,0,18,0">
                                    <ComboBoxItem Content="exFAT" Tag="EXFAT"/>
                                    <ComboBoxItem Content="NTFS" Tag="NTFS"/>
                                </ComboBox>
                                <CheckBox x:Name="ChkSecureBoot" Content="Secure Boot" IsChecked="True" VerticalAlignment="Center" Foreground="#CBD5E1"/>
                            </StackPanel>
                        </Border>
                    </Expander>

                    <StackPanel Grid.Row="3" VerticalAlignment="Bottom" Margin="0,0,0,12">
                        <ProgressBar x:Name="PrgBar" Height="14" Minimum="0" Maximum="100" Value="0" Background="#0F172A" Foreground="#38BDF8" BorderBrush="#1E3A5F" BorderThickness="1"/>
                        <TextBlock x:Name="TxtStatus" Text="Ready. Select a USB drive to begin." FontSize="12" Foreground="#94A3B8" Margin="0,8,0,0"/>
                    </StackPanel>

                    <Grid Grid.Row="4">
                        <Grid.ColumnDefinitions>
                            <ColumnDefinition Width="*"/>
                            <ColumnDefinition Width="12"/>
                            <ColumnDefinition Width="*"/>
                        </Grid.ColumnDefinitions>
                        <Button x:Name="BtnInstall" Grid.Column="0" Content="Install Now (Format USB)" Height="42" Style="{StaticResource BtnPrimary}"/>
                        <Button x:Name="BtnUpdate" Grid.Column="2" Content="Update Theme Only (Keep ISOs)" Height="42" Style="{StaticResource BtnSecondary}"/>
                    </Grid>
                </Grid>
            </TabItem>

            <!-- TAB 2: CUSTOMIZE STUDIO -->
            <TabItem Header="Customize" Background="#09101E" Foreground="#38BDF8" FontWeight="Bold">
                <StackPanel Margin="12">
                    <!-- Wallpaper -->
                    <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="12" Margin="0,0,0,10">
                        <Grid>
                            <Grid.ColumnDefinitions>
                                <ColumnDefinition Width="176"/>
                                <ColumnDefinition Width="*"/>
                            </Grid.ColumnDefinitions>
                            <Image x:Name="ImgWpThumb" Width="168" Height="94" Stretch="UniformToFill" Grid.Column="0"/>
                            <StackPanel Grid.Column="1" Margin="12,0,0,0" VerticalAlignment="Center">
                                <TextBlock Text="Wallpaper (Auto 1920x1080 PNG)" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,4"/>
                                <TextBlock x:Name="TxtWpName" Text="background.png (Default)" FontSize="12" Foreground="#CBD5E1" Margin="0,0,0,8"/>
                                <StackPanel Orientation="Horizontal">
                                    <Button x:Name="BtnChooseWp" Content="Choose Image" Style="{StaticResource BtnSmall}" Margin="0,0,8,0"/>
                                    <Button x:Name="BtnResetWp" Content="Reset Default" Style="{StaticResource BtnSmall}"/>
                                </StackPanel>
                            </StackPanel>
                        </Grid>
                    </Border>

                    <!-- Interface Colors & Style -->
                    <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="12" Margin="0,0,0,10">
                        <StackPanel>
                            <TextBlock Text="Interface Colors and Style" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,8"/>
                            <StackPanel Orientation="Horizontal" Margin="0,0,0,8">
                                <TextBlock Text="Presets:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,8,0"/>
                                <Button x:Name="BtnPreCyber" Content="Cyber Blue" Style="{StaticResource BtnSmall}" Margin="0,0,6,0"/>
                                <Button x:Name="BtnPreEmerald" Content="Emerald Mint" Style="{StaticResource BtnSmall}" Margin="0,0,6,0"/>
                                <Button x:Name="BtnPreCrimson" Content="Crimson Saber" Style="{StaticResource BtnSmall}" Margin="0,0,6,0"/>
                                <Button x:Name="BtnPreViolet" Content="Violet Neon" Style="{StaticResource BtnSmall}" Margin="0,0,6,0"/>
                                <Button x:Name="BtnPreAmber" Content="Amber Gold" Style="{StaticResource BtnSmall}" Margin="0,0,6,0"/>
                                <Button x:Name="BtnPreArctic" Content="Arctic Mono" Style="{StaticResource BtnSmall}"/>
                            </StackPanel>
                            <StackPanel Orientation="Horizontal" Margin="0,0,0,8">
                                <TextBlock Text="Accent:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Button x:Name="BtnClrAccent" Content="#38BDF8" Width="76" Height="26" Background="#38BDF8" Foreground="#050A14" FontWeight="Bold" Margin="0,0,14,0"/>
                                <TextBlock Text="Selection:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Button x:Name="BtnClrSel" Content="#2563EB" Width="76" Height="26" Background="#2563EB" Foreground="#FFFFFF" FontWeight="Bold" Margin="0,0,14,0"/>
                                <TextBlock Text="Title:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <TextBox x:Name="TxtBootTitle" Text="GrubUi" Width="170" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" VerticalContentAlignment="Center" Padding="6,0"/>
                            </StackPanel>
                            <StackPanel Orientation="Horizontal">
                                <TextBlock Text="Card Opacity (%):" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,8,0"/>
                                <Slider x:Name="SldAlpha" Minimum="40" Maximum="95" Value="72" Width="160" VerticalAlignment="Center" Margin="0,0,18,0"/>
                                <CheckBox x:Name="ChkDiag" Content="Enable Diagonal Wallpaper Panel" IsChecked="True" Foreground="#CBD5E1" VerticalAlignment="Center"/>
                            </StackPanel>
                        </StackPanel>
                    </Border>

                    <!-- Stick Man -->
                    <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="12">
                        <StackPanel>
                            <Grid Margin="0,0,0,8">
                                <TextBlock Text="Stick Man Animation (60 FPS)" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" HorizontalAlignment="Left"/>
                                <CheckBox x:Name="ChkStick" Content="Enable Stick Man" IsChecked="True" Foreground="#CBD5E1" HorizontalAlignment="Right"/>
                            </Grid>
                            <StackPanel Orientation="Horizontal">
                                <TextBlock Text="Body:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Button x:Name="BtnClrSBody" Content="#F8FAFC" Width="72" Height="26" Background="#F8FAFC" Foreground="#050A14" FontWeight="Bold" Margin="0,0,10,0"/>
                                <TextBlock Text="Scarf:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Button x:Name="BtnClrSScarf" Content="#38BDF8" Width="72" Height="26" Background="#38BDF8" Foreground="#050A14" FontWeight="Bold" Margin="0,0,10,0"/>
                                <TextBlock Text="Saber:" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Button x:Name="BtnClrSSaber" Content="#38BDF8" Width="72" Height="26" Background="#38BDF8" Foreground="#050A14" FontWeight="Bold" Margin="0,0,12,0"/>
                                <TextBlock Text="Speed (%):" VerticalAlignment="Center" Foreground="#CBD5E1" Margin="0,0,6,0"/>
                                <Slider x:Name="SldSpeed" Minimum="50" Maximum="150" Value="100" Width="115" VerticalAlignment="Center"/>
                            </StackPanel>
                        </StackPanel>
                    </Border>
                </StackPanel>
            </TabItem>

            <!-- TAB 3: ICONS, WALLPAPERS AND FOLDERS -->
            <TabItem Header="Icons, Wallpapers and Folders" Background="#09101E" Foreground="#38BDF8" FontWeight="Bold">
                <Grid Margin="12">
                    <Grid.ColumnDefinitions>
                        <ColumnDefinition Width="260"/>
                        <ColumnDefinition Width="12"/>
                        <ColumnDefinition Width="*"/>
                    </Grid.ColumnDefinitions>

                    <!-- Left Column -->
                    <Grid Grid.Column="0">
                        <Grid.RowDefinitions>
                            <RowDefinition Height="Auto"/>
                            <RowDefinition Height="*"/>
                            <RowDefinition Height="Auto"/>
                            <RowDefinition Height="Auto"/>
                        </Grid.RowDefinitions>
                        <TextBox x:Name="TxtSearchCls" Grid.Row="0" Height="30" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" VerticalContentAlignment="Center" Padding="8,0" Margin="0,0,0,8"/>
                        <ListBox x:Name="LstClasses" Grid.Row="1" Background="#09101E" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Margin="0,0,0,8">
                            <ListBox.ItemTemplate>
                                <DataTemplate>
                                    <StackPanel Margin="2,4">
                                        <TextBlock Text="{Binding Name}" FontWeight="Bold" Foreground="#F8FAFC" FontSize="12"/>
                                        <TextBlock Text="{Binding Keywords}" Foreground="#94A3B8" FontSize="11"/>
                                    </StackPanel>
                                </DataTemplate>
                            </ListBox.ItemTemplate>
                        </ListBox>
                        <Button x:Name="BtnAddSystem" Grid.Row="2" Content="+ Add System / Folder" Height="32" Style="{StaticResource BtnSecondary}" Margin="0,0,0,6"/>
                        <Button x:Name="BtnHiddenDirs" Grid.Row="3" Content="Hidden Folders (.ventoyignore)" Height="28" Style="{StaticResource BtnSmall}"/>
                    </Grid>

                    <!-- Right Column -->
                    <StackPanel Grid.Column="2">
                        <TextBlock x:Name="TxtSelClass" Text="-" FontSize="18" FontWeight="Bold" Foreground="#F8FAFC" Margin="0,0,0,8"/>

                        <!-- Icon Card -->
                        <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="12" Margin="0,0,0,10">
                            <Grid>
                                <Grid.ColumnDefinitions>
                                    <ColumnDefinition Width="136"/>
                                    <ColumnDefinition Width="*"/>
                                </Grid.ColumnDefinitions>
                                <Image x:Name="ImgClsIcon" Width="128" Height="128" Stretch="Uniform" Grid.Column="0"/>
                                <StackPanel Grid.Column="1" Margin="12,0,0,0" VerticalAlignment="Center">
                                    <TextBlock Text="System Icon (64x64 + 128x128 PNG)" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,4"/>
                                    <TextBlock x:Name="TxtClsIconSrc" Text="-" FontSize="11" Foreground="#CBD5E1" TextWrapping="Wrap" Margin="0,0,0,10"/>
                                    <StackPanel Orientation="Horizontal">
                                        <Button x:Name="BtnChgClsIcon" Content="Change Icon" Style="{StaticResource BtnSmall}" Margin="0,0,8,0"/>
                                        <Button x:Name="BtnRstClsIcon" Content="Reset" Style="{StaticResource BtnSmall}"/>
                                    </StackPanel>
                                </StackPanel>
                            </Grid>
                        </Border>

                        <!-- Diagonal Wallpaper Card -->
                        <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="10" Margin="0,0,0,8">
                            <Grid>
                                <Grid.ColumnDefinitions>
                                    <ColumnDefinition Width="120"/>
                                    <ColumnDefinition Width="*"/>
                                </Grid.ColumnDefinitions>
                                <Image x:Name="ImgClsWp" Width="112" Height="140" Stretch="Uniform" Grid.Column="0"/>
                                <StackPanel Grid.Column="1" Margin="12,0,0,0" VerticalAlignment="Center">
                                    <TextBlock Text="Diagonal Wallpaper (864x1080 Baseline JPEG)" FontSize="13" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,4"/>
                                    <TextBlock x:Name="TxtClsWpSrc" Text="-" FontSize="11" Foreground="#CBD5E1" TextWrapping="Wrap" Margin="0,0,0,10"/>
                                    <StackPanel Orientation="Horizontal">
                                        <Button x:Name="BtnChgClsWp" Content="Change Wallpaper" Style="{StaticResource BtnSmall}" Margin="0,0,8,0"/>
                                        <Button x:Name="BtnRstClsWp" Content="Reset" Style="{StaticResource BtnSmall}"/>
                                    </StackPanel>
                                </StackPanel>
                            </Grid>
                        </Border>

                        <!-- Display Name and Caption Card -->
                        <Border Background="#0D1628" BorderBrush="#1E3A5F" BorderThickness="1" CornerRadius="10" Padding="10">
                            <StackPanel>
                                <TextBlock Text="Display Name and Caption (Folders / Items)" FontSize="12" FontWeight="Bold" Foreground="#38BDF8" Margin="0,0,0,6"/>
                                <Grid>
                                    <Grid.ColumnDefinitions>
                                        <ColumnDefinition Width="*"/>
                                        <ColumnDefinition Width="8"/>
                                        <ColumnDefinition Width="*"/>
                                        <ColumnDefinition Width="8"/>
                                        <ColumnDefinition Width="Auto"/>
                                    </Grid.ColumnDefinitions>
                                    <TextBox x:Name="TxtMetaAlias" Grid.Column="0" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" ToolTip="Display Name (menu_alias)"/>
                                    <TextBox x:Name="TxtMetaTip" Grid.Column="2" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" ToolTip="Caption (menu_tip)"/>
                                    <Button x:Name="BtnSaveMeta" Grid.Column="4" Content="Stage Name/Tip" Style="{StaticResource BtnSmall}"/>
                                </Grid>
                            </StackPanel>
                        </Border>
                    </StackPanel>
                </Grid>
            </TabItem>
        </TabControl>
    </Grid>
</Window>
"@

$Reader = New-Object System.Xml.XmlNodeReader $XAML
$Window = [Windows.Markup.XamlReader]::Load($Reader)

$ImgLogo = $Window.FindName("ImgLogo")
$CmbUsb = $Window.FindName("CmbUsb")
$BtnRefresh = $Window.FindName("BtnRefresh")
$TxtUsbModel = $Window.FindName("TxtUsbModel")
$TxtUsbPart = $Window.FindName("TxtUsbPart")
$TxtUsbSerial = $Window.FindName("TxtUsbSerial")
$CmbPart = $Window.FindName("CmbPart")
$CmbFs = $Window.FindName("CmbFs")
$ChkSecureBoot = $Window.FindName("ChkSecureBoot")
$PrgBar = $Window.FindName("PrgBar")
$TxtStatus = $Window.FindName("TxtStatus")
$BtnInstall = $Window.FindName("BtnInstall")
$BtnUpdate = $Window.FindName("BtnUpdate")

$ImgWpThumb = $Window.FindName("ImgWpThumb")
$TxtWpName = $Window.FindName("TxtWpName")
$BtnChooseWp = $Window.FindName("BtnChooseWp")
$BtnResetWp = $Window.FindName("BtnResetWp")
$BtnClrAccent = $Window.FindName("BtnClrAccent")
$BtnClrSel = $Window.FindName("BtnClrSel")
$TxtBootTitle = $Window.FindName("TxtBootTitle")
$SldAlpha = $Window.FindName("SldAlpha")
$ChkDiag = $Window.FindName("ChkDiag")
$ChkStick = $Window.FindName("ChkStick")
$BtnClrSBody = $Window.FindName("BtnClrSBody")
$BtnClrSScarf = $Window.FindName("BtnClrSScarf")
$BtnClrSSaber = $Window.FindName("BtnClrSSaber")
$SldSpeed = $Window.FindName("SldSpeed")

$TxtSearchCls = $Window.FindName("TxtSearchCls")
$LstClasses = $Window.FindName("LstClasses")
$BtnAddSystem = $Window.FindName("BtnAddSystem")
$TxtSelClass = $Window.FindName("TxtSelClass")
$ImgClsIcon = $Window.FindName("ImgClsIcon")
$TxtClsIconSrc = $Window.FindName("TxtClsIconSrc")
$BtnChgClsIcon = $Window.FindName("BtnChgClsIcon")
$BtnRstClsIcon = $Window.FindName("BtnRstClsIcon")
$ImgClsWp = $Window.FindName("ImgClsWp")
$TxtClsWpSrc = $Window.FindName("TxtClsWpSrc")
$BtnChgClsWp = $Window.FindName("BtnChgClsWp")
$BtnRstClsWp = $Window.FindName("BtnRstClsWp")
$BtnHiddenDirs = $Window.FindName("BtnHiddenDirs")
$TxtMetaAlias = $Window.FindName("TxtMetaAlias")
$TxtMetaTip = $Window.FindName("TxtMetaTip")
$BtnSaveMeta = $Window.FindName("BtnSaveMeta")

$script:CustomWpPath = $null
$script:CustomIcons = @{}
$script:CustomWps = @{}
$script:AddedClasses = New-Object System.Collections.ArrayList
$script:AddedAliases = New-Object System.Collections.ArrayList
$script:AddedTips = New-Object System.Collections.ArrayList
$script:HiddenFolders = @{}
$script:AllClassItems = @()
$script:SelectedClass = $null
$script:SelBorderHex = "#60A5FA"
$script:BeamHex = "#00E5FF"
$script:SparkHex = "#7DD3FC"

$ThemeDir = Join-Path $BaseDir "payload\ventoy\theme\grubui_boots"
$VentoyJsonPath = Join-Path $BaseDir "payload\ventoy\ventoy.json"

function Load-PreviewImage($imgCtrl, [string]$path, [int]$decodeW) {
    $imgCtrl.Source = $null
    if ($path -and (Test-Path $path)) {
        try {
            $b = New-Object System.Windows.Media.Imaging.BitmapImage
            $b.BeginInit()
            $b.UriSource = New-Object System.Uri($path)
            $b.CacheOption = [System.Windows.Media.Imaging.BitmapCacheOption]::OnLoad
            if ($decodeW -gt 0) { $b.DecodePixelWidth = $decodeW }
            $b.EndInit()
            $imgCtrl.Source = $b
        } catch {}
    }
}

function Refresh-ClassPreview {
    $c = $script:SelectedClass
    if (-not $c) { return }
    $TxtSelClass.Text = $c
    if ($script:CustomIcons.ContainsKey($c) -and (Test-Path $script:CustomIcons[$c])) {
        $icoSrc = $script:CustomIcons[$c]
        $TxtClsIconSrc.Text = "Custom staged: " + [System.IO.Path]::GetFileName($icoSrc)
    } else {
        $pBig = Join-Path $ThemeDir "icons_big\$c.png"
        $pReg = Join-Path $ThemeDir "icons\$c.png"
        if (Test-Path $pBig) { $icoSrc = $pBig; $TxtClsIconSrc.Text = "icons_big\$c.png" }
        elseif (Test-Path $pReg) { $icoSrc = $pReg; $TxtClsIconSrc.Text = "icons\$c.png" }
        else { $icoSrc = $null; $TxtClsIconSrc.Text = "-" }
    }
    Load-PreviewImage $ImgClsIcon $icoSrc 128

    if ($script:CustomWps.ContainsKey($c) -and (Test-Path $script:CustomWps[$c])) {
        $wpSrc = $script:CustomWps[$c]
        $TxtClsWpSrc.Text = "Custom staged: " + [System.IO.Path]::GetFileName($wpSrc)
    } else {
        $pWp = Join-Path $ThemeDir "wallpapers\$c.jpg"
        $pDef = Join-Path $ThemeDir "wallpapers\default.jpg"
        if (Test-Path $pWp) { $wpSrc = $pWp; $TxtClsWpSrc.Text = "wallpapers\$c.jpg" }
        elseif (Test-Path $pDef) { $wpSrc = $pDef; $TxtClsWpSrc.Text = "Fallback: default.jpg (no dedicated wallpaper)" }
        else { $wpSrc = $null; $TxtClsWpSrc.Text = "-" }
    }
    Load-PreviewImage $ImgClsWp $wpSrc 160

    $dirKey = "/$c"
    foreach ($x in $script:AddedClasses) { if ($x.class -eq $c -and $x.dir) { $dirKey = $x.dir; break } }
    $curAlias = ""; $curTip = ""
    if (Test-Path $VentoyJsonPath) {
        try {
            $vj = Get-Content $VentoyJsonPath -Raw -Encoding UTF8 | ConvertFrom-Json
            foreach ($x in $vj.menu_class) { if ($x.class -eq $c -and ($x.dir -or $x.parent)) { $dirKey = ($x.dir, $x.parent | Where-Object { $_ } | Select-Object -First 1); break } }
            foreach ($x in $vj.menu_alias) { if ($x.dir -eq $dirKey) { $curAlias = ([string]$x.alias).Replace(" -->", "") } }
            foreach ($x in $vj.menu_tip.tips) { if ($x.dir -eq $dirKey) { $curTip = [string]$x.tip } }
        } catch {}
    }
    foreach ($x in $script:AddedAliases) { if ($x.dir -eq $dirKey) { $curAlias = $x.alias } }
    foreach ($x in $script:AddedTips) { if ($x.dir -eq $dirKey) { $curTip = $x.tip } }
    $TxtMetaAlias.Text = $curAlias
    $TxtMetaTip.Text = $curTip
}

$BtnSaveMeta.Add_Click({
    $c = $script:SelectedClass
    if (-not $c) { return }
    $dirKey = "/$c"
    foreach ($x in $script:AddedClasses) { if ($x.class -eq $c -and $x.dir) { $dirKey = $x.dir; break } }
    $al = ($TxtMetaAlias.Text.Trim().Replace(" -->", "") -replace '&', '')
    $tp = ($TxtMetaTip.Text.Trim() -replace '&', '')
    if ($al) { $script:AddedAliases.Add(@{ dir = $dirKey; alias = $al }) | Out-Null }
    if ($tp) { $script:AddedTips.Add(@{ dir = $dirKey; tip = $tp }) | Out-Null }
})

function Filter-ClassesList([string]$selectCls = $null) {
    $q = $TxtSearchCls.Text.Trim().ToLower()
    $LstClasses.Items.Clear()
    $selObj = $null
    foreach ($it in $script:AllClassItems) {
        if (-not $q -or $it.Name.ToLower().Contains($q) -or $it.Keywords.ToLower().Contains($q)) {
            $LstClasses.Items.Add($it) | Out-Null
            if ($selectCls -and $it.Name -eq $selectCls) { $selObj = $it }
        }
    }
    if ($selObj) { $LstClasses.SelectedItem = $selObj; $LstClasses.ScrollIntoView($selObj) }
    elseif ($LstClasses.Items.Count -gt 0) { $LstClasses.SelectedIndex = 0 }
}

function Load-ClassesList([string]$selectCls = $null) {
    $clsKw = @{}
    if (Test-Path $VentoyJsonPath) {
        try {
            $vj = Get-Content $VentoyJsonPath -Raw -Encoding UTF8 | ConvertFrom-Json
            foreach ($m in $vj.menu_class) {
                $c = [string]$m.class
                $k = [string]($m.key, $m.dir, $m.parent | Where-Object { $_ } | Select-Object -First 1)
                if ($c) {
                    if (-not $clsKw.ContainsKey($c)) { $clsKw[$c] = New-Object System.Collections.ArrayList }
                    if ($k -and ($clsKw[$c] -notcontains $k)) { $clsKw[$c].Add($k) | Out-Null }
                }
            }
        } catch {}
    }
    foreach ($m in $script:AddedClasses) {
        if (-not $clsKw.ContainsKey($m.class)) { $clsKw[$m.class] = New-Object System.Collections.ArrayList }
        if ($clsKw[$m.class] -notcontains $m.key) { $clsKw[$m.class].Add($m.key) | Out-Null }
    }
    $allSet = New-Object System.Collections.Generic.HashSet[string]
    foreach ($k in $clsKw.Keys) { $allSet.Add($k) | Out-Null }
    foreach ($sub in @("icons", "icons_big", "wallpapers")) {
        $d = Join-Path $ThemeDir $sub
        if (Test-Path $d) {
            Get-ChildItem $d -File | ForEach-Object { $allSet.Add($_.BaseName) | Out-Null }
        }
    }
    $sorted = $allSet | Sort-Object
    $script:AllClassItems = @()
    foreach ($c in $sorted) {
        $kws = if ($clsKw.ContainsKey($c) -and $clsKw[$c].Count -gt 0) { ($clsKw[$c] | Select-Object -First 3) -join ", " } else { "Built-in / Theme" }
        $script:AllClassItems += [PSCustomObject]@{ Name = $c; Keywords = $kws }
    }
    Filter-ClassesList $selectCls
}

$TxtSearchCls.Add_TextChanged({ Filter-ClassesList })
$LstClasses.Add_SelectionChanged({
    if ($LstClasses.SelectedItem) {
        $script:SelectedClass = $LstClasses.SelectedItem.Name
        Refresh-ClassPreview
    }
})

$BtnChgClsIcon.Add_Click({
    if (-not $script:SelectedClass) { return }
    $dlg = New-Object Microsoft.Win32.OpenFileDialog
    $dlg.Filter = "Icons|*.png;*.jpg;*.jpeg;*.ico;*.bmp;*.webp"
    if ($dlg.ShowDialog()) {
        $script:CustomIcons[$script:SelectedClass] = $dlg.FileName
        Refresh-ClassPreview
    }
})
$BtnRstClsIcon.Add_Click({
    if ($script:SelectedClass -and $script:CustomIcons.ContainsKey($script:SelectedClass)) {
        $script:CustomIcons.Remove($script:SelectedClass)
        Refresh-ClassPreview
    }
})
$BtnChgClsWp.Add_Click({
    if (-not $script:SelectedClass) { return }
    $dlg = New-Object Microsoft.Win32.OpenFileDialog
    $dlg.Filter = "Images|*.png;*.jpg;*.jpeg;*.bmp;*.webp"
    if ($dlg.ShowDialog()) {
        $script:CustomWps[$script:SelectedClass] = $dlg.FileName
        Refresh-ClassPreview
    }
})
$BtnRstClsWp.Add_Click({
    if ($script:SelectedClass -and $script:CustomWps.ContainsKey($script:SelectedClass)) {
        $script:CustomWps.Remove($script:SelectedClass)
        Refresh-ClassPreview
    }
})

$BtnAddSystem.Add_Click({
    [xml]$dlgXml = @"
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="Add System or Folder Rule" Height="315" Width="410"
        WindowStartupLocation="CenterOwner" ResizeMode="NoResize"
        Background="#050A14" Foreground="#F8FAFC" FontFamily="Segoe UI">
    <StackPanel Margin="16">
        <TextBlock Text="Class Name (e.g. myos or dir_custom):" Margin="0,0,0,4" Foreground="#CBD5E1"/>
        <TextBox x:Name="TxtNewCls" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" Margin="0,0,0,8"/>
        <TextBlock Text="ISO Keyword or Folder Path (e.g. myos-live or /MyFolder):" Margin="0,0,0,4" Foreground="#CBD5E1"/>
        <TextBox x:Name="TxtNewKw" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" Margin="0,0,0,8"/>
        <TextBlock Text="Display Name (optional, menu_alias):" Margin="0,0,0,4" Foreground="#CBD5E1"/>
        <TextBox x:Name="TxtNewAl" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" Margin="0,0,0,8"/>
        <TextBlock Text="Caption / Tip (optional, menu_tip):" Margin="0,0,0,4" Foreground="#CBD5E1"/>
        <TextBox x:Name="TxtNewTp" Height="26" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" Margin="0,0,0,12"/>
        <StackPanel Orientation="Horizontal" HorizontalAlignment="Right">
            <Button x:Name="BtnDlgCancel" Content="Cancel" Width="84" Height="30" Margin="0,0,8,0" Background="#0F172A" Foreground="#CBD5E1"/>
            <Button x:Name="BtnDlgOk" Content="Add" Width="84" Height="30" Background="#2563EB" Foreground="#FFFFFF" FontWeight="Bold"/>
        </StackPanel>
    </StackPanel>
</Window>
"@
    $dReader = New-Object System.Xml.XmlNodeReader $dlgXml
    $dlgWin = [Windows.Markup.XamlReader]::Load($dReader)
    $dlgWin.Owner = $Window
    $txtC = $dlgWin.FindName("TxtNewCls")
    $txtK = $dlgWin.FindName("TxtNewKw")
    $txtA = $dlgWin.FindName("TxtNewAl")
    $txtT = $dlgWin.FindName("TxtNewTp")
    $dlgWin.FindName("BtnDlgCancel").Add_Click({ $dlgWin.DialogResult = $false; $dlgWin.Close() })
    $dlgWin.FindName("BtnDlgOk").Add_Click({ $dlgWin.DialogResult = $true; $dlgWin.Close() })
    if ($dlgWin.ShowDialog()) {
        $k = ($txtK.Text.Trim() -replace '&', '')
        $rawC = $txtC.Text.Trim().ToLower()
        if (-not $rawC -and $k.StartsWith("/")) { $rawC = "dir_" + ($k.Trim("/") -replace '/', '_') }
        $c = ($rawC -replace '[^a-z0-9_\-+]', '')
        $al = ($txtA.Text.Trim().Replace(" -->", "") -replace '&', '')
        $tp = ($txtT.Text.Trim() -replace '&', '')
        if ($c -and $k) {
            if ($k.StartsWith("/")) {
                $script:AddedClasses.Add(@{ dir = $k; class = $c }) | Out-Null
                if ($al) { $script:AddedAliases.Add(@{ dir = $k; alias = $al }) | Out-Null }
                if ($tp) { $script:AddedTips.Add(@{ dir = $k; tip = $tp }) | Out-Null }
            } else {
                $script:AddedClasses.Add(@{ key = $k; class = $c }) | Out-Null
            }
            Load-ClassesList $c
        }
    }
})

$BtnHiddenDirs.Add_Click({
    [xml]$hXml = @"
<Window xmlns="http://schemas.microsoft.com/winfx/2006/xaml/presentation"
        xmlns:x="http://schemas.microsoft.com/winfx/2006/xaml"
        Title="Hidden Folders (.ventoyignore)" Height="340" Width="460"
        WindowStartupLocation="CenterOwner" ResizeMode="NoResize"
        Background="#050A14" Foreground="#F8FAFC" FontFamily="Segoe UI">
    <Grid Margin="14">
        <Grid.RowDefinitions>
            <RowDefinition Height="Auto"/>
            <RowDefinition Height="Auto"/>
            <RowDefinition Height="*"/>
            <RowDefinition Height="Auto"/>
        </Grid.RowDefinitions>
        <TextBlock Grid.Row="0" Text="Folders marked as hidden receive a .ventoyignore file on the USB drive so Ventoy skips them." TextWrapping="Wrap" Foreground="#CBD5E1" FontSize="12" Margin="0,0,0,8"/>
        <StackPanel Grid.Row="1" Orientation="Horizontal" Margin="0,0,0,8">
            <TextBox x:Name="TxtHidePath" Width="230" Height="28" Background="#0F172A" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Padding="6,2" Margin="0,0,6,0"/>
            <Button x:Name="BtnDoHide" Content="Hide" Width="78" Height="28" Background="#2563EB" Foreground="#FFFFFF" Margin="0,0,6,0"/>
            <Button x:Name="BtnDoUnhide" Content="Unhide" Width="88" Height="28" Background="#0F172A" Foreground="#38BDF8"/>
        </StackPanel>
        <ListBox x:Name="LstHidden" Grid.Row="2" Background="#09101E" Foreground="#F8FAFC" BorderBrush="#1E3A5F" Margin="0,0,0,8"/>
        <StackPanel Grid.Row="3" Orientation="Horizontal" HorizontalAlignment="Right">
            <Button x:Name="BtnRemHidden" Content="Remove Selected" Width="120" Height="28" Background="#0F172A" Foreground="#CBD5E1" Margin="0,0,8,0"/>
            <Button x:Name="BtnCloseHidden" Content="Close" Width="80" Height="28" Background="#2563EB" Foreground="#FFFFFF"/>
        </StackPanel>
    </Grid>
</Window>
"@
    $hReader = New-Object System.Xml.XmlNodeReader $hXml
    $hWin = [Windows.Markup.XamlReader]::Load($hReader)
    $hWin.Owner = $Window
    $txtP = $hWin.FindName("TxtHidePath")
    $lstH = $hWin.FindName("LstHidden")
    $refreshH = {
        $lstH.Items.Clear()
        foreach ($k in ($script:HiddenFolders.Keys | Sort-Object)) {
            $st = if ($script:HiddenFolders[$k]) { "HIDE (.ventoyignore)" } else { "UNHIDE (Remove)" }
            $lstH.Items.Add("$k  [$st]") | Out-Null
        }
    }
    & $refreshH
    $hWin.FindName("BtnDoHide").Add_Click({
        $p = $txtP.Text.Trim()
        if ($p) { if (-not $p.StartsWith("/")) { $p = "/" + $p }; $script:HiddenFolders[$p.TrimEnd("/")] = $true; $txtP.Text = ""; & $refreshH }
    })
    $hWin.FindName("BtnDoUnhide").Add_Click({
        $p = $txtP.Text.Trim()
        if ($p) { if (-not $p.StartsWith("/")) { $p = "/" + $p }; $script:HiddenFolders[$p.TrimEnd("/")] = $false; $txtP.Text = ""; & $refreshH }
    })
    $hWin.FindName("BtnRemHidden").Add_Click({
        if ($lstH.SelectedItem) {
            $p = ([string]$lstH.SelectedItem).Split(" ")[0]
            if ($script:HiddenFolders.ContainsKey($p)) { $script:HiddenFolders.Remove($p); & $refreshH }
        }
    })
    $hWin.FindName("BtnCloseHidden").Add_Click({ $hWin.Close() })
    $hWin.ShowDialog() | Out-Null
})

Load-ClassesList

function Set-BtnColor($btn, [string]$hex) {
    $btn.Content = $hex.ToUpper()
    $btn.Background = (New-Object System.Windows.Media.BrushConverter).ConvertFromString($hex)
}

function Pick-Color($btn) {
    $dlg = New-Object System.Windows.Forms.ColorDialog
    if ($dlg.ShowDialog() -eq "OK") {
        $hex = ("#{0:X2}{1:X2}{2:X2}" -f $dlg.Color.R, $dlg.Color.G, $dlg.Color.B)
        Set-BtnColor $btn $hex
    }
}

$BtnClrAccent.Add_Click({ Pick-Color $BtnClrAccent })
$BtnClrSel.Add_Click({ Pick-Color $BtnClrSel })
$BtnClrSBody.Add_Click({ Pick-Color $BtnClrSBody })
$BtnClrSScarf.Add_Click({ Pick-Color $BtnClrSScarf })
$BtnClrSSaber.Add_Click({ Pick-Color $BtnClrSSaber })

function Apply-Preset($acc, $sel, $selB, $body, $scarf, $saber, $beam, $spark) {
    Set-BtnColor $BtnClrAccent $acc
    Set-BtnColor $BtnClrSel $sel
    Set-BtnColor $BtnClrSBody $body
    Set-BtnColor $BtnClrSScarf $scarf
    Set-BtnColor $BtnClrSSaber $saber
    $script:SelBorderHex = $selB
    $script:BeamHex = $beam
    $script:SparkHex = $spark
}

$Window.FindName("BtnPreCyber").Add_Click({ Apply-Preset "#38BDF8" "#2563EB" "#60A5FA" "#F8FAFC" "#38BDF8" "#38BDF8" "#00E5FF" "#7DD3FC" })
$Window.FindName("BtnPreEmerald").Add_Click({ Apply-Preset "#10B981" "#059669" "#34D399" "#ECFDF5" "#10B981" "#10B981" "#34D399" "#6EE7B7" })
$Window.FindName("BtnPreCrimson").Add_Click({ Apply-Preset "#F43F5E" "#E11D48" "#FB7185" "#FFF1F2" "#F43F5E" "#F43F5E" "#FF2A5F" "#FDA4AF" })
$Window.FindName("BtnPreViolet").Add_Click({ Apply-Preset "#A855F7" "#7C3AED" "#C084FC" "#FAF5FF" "#A855F7" "#A855F7" "#C026D3" "#D8B4FE" })
$Window.FindName("BtnPreAmber").Add_Click({ Apply-Preset "#F59E0B" "#D97706" "#FBBF24" "#FFFBEB" "#F59E0B" "#F59E0B" "#FCD34D" "#FDE68A" })
$Window.FindName("BtnPreArctic").Add_Click({ Apply-Preset "#E2E8F0" "#475569" "#94A3B8" "#FFFFFF" "#CBD5E1" "#E2E8F0" "#F8FAFC" "#CBD5E1" })

function Load-Thumb([string]$path) {
    if (Test-Path $path) {
        try {
            $b = New-Object System.Windows.Media.Imaging.BitmapImage
            $b.BeginInit()
            $b.UriSource = New-Object System.Uri($path)
            $b.CacheOption = [System.Windows.Media.Imaging.BitmapCacheOption]::OnLoad
            $b.DecodePixelWidth = 240
            $b.EndInit()
            $ImgWpThumb.Source = $b
        } catch {}
    }
}

$BtnChooseWp.Add_Click({
    $dlg = New-Object Microsoft.Win32.OpenFileDialog
    $dlg.Filter = "Images|*.png;*.jpg;*.jpeg;*.bmp;*.webp"
    if ($dlg.ShowDialog()) {
        $script:CustomWpPath = $dlg.FileName
        $TxtWpName.Text = [System.IO.Path]::GetFileName($dlg.FileName)
        Load-Thumb $dlg.FileName
    }
})

$BtnResetWp.Add_Click({
    $script:CustomWpPath = $null
    $TxtWpName.Text = "background.png (Default)"
    Load-Thumb $DefaultWpPath
})

Load-Thumb $DefaultWpPath

if (Test-Path $IconPath) {
    try {
        $bmp = New-Object System.Windows.Media.Imaging.BitmapImage
        $bmp.BeginInit()
        $bmp.UriSource = New-Object System.Uri($IconPath)
        $bmp.CacheOption = [System.Windows.Media.Imaging.BitmapCacheOption]::OnLoad
        $bmp.EndInit()
        $Window.Icon = $bmp
        $ImgLogo.Source = $bmp
    } catch {}
}

$script:UsbDisks = @()
$script:SyncState = [hashtable]::Synchronized(@{ Done = $false; Error = $null; Status = "Working..."; Progress = 10 })

function Refresh-UsbList {
    $CmbUsb.Items.Clear()
    $script:UsbDisks = @(Get-Disk | Where-Object { $_.BusType -eq 'USB' -and $_.OperationalStatus -eq 'Online' })
    if ($script:UsbDisks.Count -eq 0) {
        $CmbUsb.Items.Add("No online USB drives detected") | Out-Null
        $CmbUsb.SelectedIndex = 0
        $TxtUsbModel.Text = "-"
        $TxtUsbPart.Text = "-"
        $TxtUsbSerial.Text = "-"
        return
    }
    foreach ($d in $script:UsbDisks) {
        $gb = [math]::Round($d.Size / 1GB, 2)
        $CmbUsb.Items.Add(("Disk {0}: {1} ({2} GB)" -f $d.Number, $d.FriendlyName, $gb)) | Out-Null
    }
    $CmbUsb.SelectedIndex = 0
}

$CmbUsb.Add_SelectionChanged({
    $idx = $CmbUsb.SelectedIndex
    if ($idx -lt 0 -or $idx -ge $script:UsbDisks.Count) { return }
    $d = $script:UsbDisks[$idx]
    $gb = [math]::Round($d.Size / 1GB, 2)
    $TxtUsbModel.Text = "$($d.FriendlyName) ($gb GB)"
    $TxtUsbPart.Text = "Partition Style: $($d.PartitionStyle)"
    $TxtUsbSerial.Text = "Serial: $($d.SerialNumber)"
})

$BtnRefresh.Add_Click({ Refresh-UsbList })

function Start-Worker([string]$Mode) {
    $idx = $CmbUsb.SelectedIndex
    if ($idx -lt 0 -or $idx -ge $script:UsbDisks.Count) { return }
    $d = $script:UsbDisks[$idx]
    if ($d.BusType -ne 'USB' -or $d.IsBoot -or $d.IsSystem) {
        [System.Windows.MessageBox]::Show("Safety lock blocked non-USB or system disk.", "Error", "OK", "Error") | Out-Null
        return
    }

    $partStyle = ($CmbPart.SelectedItem).Tag
    $fsType = ($CmbFs.SelectedItem).Tag
    $useSB = [bool]$ChkSecureBoot.IsChecked

    $customCfg = @{
        TitleText = ($TxtBootTitle.Text.Trim() -replace "&", "")
        AccentHex = [string]$BtnClrAccent.Content
        SelHex = [string]$BtnClrSel.Content
        SelBorderHex = $script:SelBorderHex
        AlphaVal = [int][math]::Round(($SldAlpha.Value / 100.0) * 255)
        DiagEn = $(if ($ChkDiag.IsChecked) { 1 } else { 0 })
        StickEn = $(if ($ChkStick.IsChecked) { 1 } else { 0 })
        SpeedPct = [int][math]::Round($SldSpeed.Value)
        BodyHex = [string]$BtnClrSBody.Content
        ScarfHex = [string]$BtnClrSScarf.Content
        SaberHex = [string]$BtnClrSSaber.Content
        BeamHex = $script:BeamHex
        SparkHex = $script:SparkHex
        CustomWp = $script:CustomWpPath
        CustomIcons = $script:CustomIcons.Clone()
        CustomWps = $script:CustomWps.Clone()
        AddedClasses = @($script:AddedClasses.ToArray())
        AddedAliases = @($script:AddedAliases.ToArray())
        AddedTips = @($script:AddedTips.ToArray())
        HiddenFolders = $script:HiddenFolders.Clone()
    }
    if (-not $customCfg.TitleText) { $customCfg.TitleText = "GrubUi" }

    if ($Mode -eq "fresh") {
        $msg = "ALL DATA on Disk $($d.Number) ($($d.FriendlyName)) will be erased.`n`nContinue with fresh install ($partStyle, $fsType)?"
        $res = [System.Windows.MessageBox]::Show($msg, "Confirm USB Format", "YesNo", "Warning")
        if ($res -ne "Yes") { return }
    }

    $BtnInstall.IsEnabled = $false
    $BtnUpdate.IsEnabled = $false
    $BtnRefresh.IsEnabled = $false
    $script:SyncState.Done = $false
    $script:SyncState.Error = $null
    $script:SyncState.Progress = 5
    $script:SyncState.Status = "Starting..."

    $ps = [powershell]::Create()
    $ps.AddScript({
        param($BaseDir, $DiskNum, $Mode, $PartStyle, $FsType, $UseSB, $CustomCfg, $Sync)
        $ErrorActionPreference = "Stop"
        Add-Type -AssemblyName System.Drawing
        try {
            $PayloadEfi = Join-Path $BaseDir "payload\efi"
            $PayloadVentoy = Join-Path $BaseDir "payload\ventoy"
            $PayloadRoot = Join-Path $BaseDir "payload"
            $VentoyExe = Join-Path $BaseDir "tools\ventoy-windows\Ventoy2Disk.exe"

            function Get-FreeLetter {
                $used = (Get-Volume | Where-Object { $_.DriveLetter } | ForEach-Object { [string]$_.DriveLetter })
                foreach ($c in @('V','W','Y','Z','T','U','S','R','Q','P','O','N','M')) {
                    if ($used -notcontains $c) { return $c }
                }
                throw "No free drive letter."
            }
            function Mount-Part([int]$dn, [int]$pn, [string]$lt) {
                try { Add-PartitionAccessPath -DiskNumber $dn -PartitionNumber $pn -AccessPath "${lt}:" -ErrorAction Stop }
                catch { "select disk $dn`nselect partition $pn`nassign letter=$lt`nexit" | diskpart | Out-Null }
                Start-Sleep -Seconds 2
            }
            function Unmount-Part([int]$dn, [int]$pn, [string]$lt) {
                try { Remove-PartitionAccessPath -DiskNumber $dn -PartitionNumber $pn -AccessPath "${lt}:" -ErrorAction Stop }
                catch { "select disk $dn`nselect partition $pn`nremove letter=$lt`nexit" | diskpart | Out-Null }
            }
            function Recolor-Png([string]$path, [string]$hex) {
                if (-not (Test-Path $path)) { return }
                $tc = [System.Drawing.ColorTranslator]::FromHtml($hex)
                $src = [System.Drawing.Bitmap]::FromFile($path)
                $dst = New-Object System.Drawing.Bitmap($src.Width, $src.Height, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
                for ($y = 0; $y -lt $src.Height; $y++) {
                    for ($x = 0; $x -lt $src.Width; $x++) {
                        $p = $src.GetPixel($x, $y)
                        if ($p.A -eq 0) { $dst.SetPixel($x, $y, $p); continue }
                        $maxC = [math]::Max($p.R, [math]::Max($p.G, $p.B))
                        $minC = [math]::Min($p.R, [math]::Min($p.G, $p.B))
                        $lum = ($p.R * 299 + $p.G * 587 + $p.B * 114) / 1000
                        if (($maxC - $minC) -gt 25 -or $lum -gt 70) {
                            $sc = $maxC / 255.0
                            $nr = [math]::Min(255, [int]($tc.R * $sc))
                            $ng = [math]::Min(255, [int]($tc.G * $sc))
                            $nb = [math]::Min(255, [int]($tc.B * $sc))
                            $dst.SetPixel($x, $y, [System.Drawing.Color]::FromArgb($p.A, $nr, $ng, $nb))
                        } else { $dst.SetPixel($x, $y, $p) }
                    }
                }
                $src.Dispose()
                $dst.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
                $dst.Dispose()
            }
            function Convert-Wallpaper1080p([string]$srcPath, [string]$dstPath) {
                $src = [System.Drawing.Image]::FromFile($srcPath)
                $tw = 1920; $th = 1080
                $sr = $src.Width / $src.Height; $dr = $tw / $th
                if ($sr -gt $dr) {
                    $cw = [int]($src.Height * $dr); $ch = $src.Height
                    $cx = [int](($src.Width - $cw) / 2); $cy = 0
                } else {
                    $cw = $src.Width; $ch = [int]($src.Width / $dr)
                    $cx = 0; $cy = [int](($src.Height - $ch) / 2)
                }
                $dst = New-Object System.Drawing.Bitmap($tw, $th)
                $g = [System.Drawing.Graphics]::FromImage($dst)
                $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                $g.DrawImage($src, (New-Object System.Drawing.Rectangle(0, 0, $tw, $th)), (New-Object System.Drawing.Rectangle($cx, $cy, $cw, $ch)), [System.Drawing.GraphicsUnit]::Pixel)
                $g.Dispose(); $src.Dispose()
                $dst.Save($dstPath, [System.Drawing.Imaging.ImageFormat]::Png)
                $dst.Dispose()
            }
            function Convert-IconPngs([string]$srcPath, [string]$dst64, [string]$dst128) {
                $srcBmp = $null
                if ($srcPath.ToLower().EndsWith(".ico")) {
                    try {
                        $ico = New-Object System.Drawing.Icon($srcPath, 128, 128)
                        $srcBmp = $ico.ToBitmap()
                        $ico.Dispose()
                    } catch { $srcBmp = [System.Drawing.Image]::FromFile($srcPath) }
                } else {
                    $srcBmp = [System.Drawing.Image]::FromFile($srcPath)
                }
                foreach ($pair in @(@($dst64, 64), @($dst128, 128))) {
                    $dstFile = $pair[0]; $sz = $pair[1]
                    $ratio = [Math]::Min($sz / $srcBmp.Width, $sz / $srcBmp.Height)
                    $nw = [Math]::Max(1, [int][Math]::Round($srcBmp.Width * $ratio))
                    $nh = [Math]::Max(1, [int][Math]::Round($srcBmp.Height * $ratio))
                    $ox = [int](($sz - $nw) / 2); $oy = [int](($sz - $nh) / 2)
                    $dst = New-Object System.Drawing.Bitmap($sz, $sz, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
                    $g = [System.Drawing.Graphics]::FromImage($dst)
                    $g.Clear([System.Drawing.Color]::Transparent)
                    $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                    $g.DrawImage($srcBmp, (New-Object System.Drawing.Rectangle($ox, $oy, $nw, $nh)))
                    $g.Dispose()
                    $dst.Save($dstFile, [System.Drawing.Imaging.ImageFormat]::Png)
                    $dst.Dispose()
                }
                $srcBmp.Dispose()
            }
            function Convert-DiagonalWallpaperJpg([string]$srcPath, [string]$dstPath) {
                $src = [System.Drawing.Image]::FromFile($srcPath)
                $tw = 864; $th = 1080
                $sr = $src.Width / $src.Height; $dr = $tw / $th
                if ($sr -gt $dr) {
                    $cw = [int]($src.Height * $dr); $ch = $src.Height
                    $cx = [int](($src.Width - $cw) / 2); $cy = 0
                } else {
                    $cw = $src.Width; $ch = [int]($src.Width / $dr)
                    $cx = 0; $cy = [int](($src.Height - $ch) / 2)
                }
                $dst = New-Object System.Drawing.Bitmap($tw, $th, [System.Drawing.Imaging.PixelFormat]::Format24bppRgb)
                $g = [System.Drawing.Graphics]::FromImage($dst)
                $g.Clear([System.Drawing.Color]::FromArgb(5, 10, 20))
                $g.InterpolationMode = [System.Drawing.Drawing2D.InterpolationMode]::HighQualityBicubic
                $g.DrawImage($src, (New-Object System.Drawing.Rectangle(0, 0, $tw, $th)), (New-Object System.Drawing.Rectangle($cx, $cy, $cw, $ch)), [System.Drawing.GraphicsUnit]::Pixel)
                $g.Dispose(); $src.Dispose()
                $jpegCodec = [System.Drawing.Imaging.ImageCodecInfo]::GetImageEncoders() | Where-Object { $_.MimeType -eq "image/jpeg" } | Select-Object -First 1
                $encParams = New-Object System.Drawing.Imaging.EncoderParameters(1)
                $encParams.Param[0] = New-Object System.Drawing.Imaging.EncoderParameter([System.Drawing.Imaging.Encoder]::Quality, 86L)
                $dst.Save($dstPath, $jpegCodec, $encParams)
                $dst.Dispose()
            }

            if ($Mode -eq "fresh") {
                $Sync.Status = "Running Ventoy 1.1.19 CLI ($PartStyle, $FsType)..."
                $Sync.Progress = 25
                $vArgs = @("VTOYCLI", "/I", "/PhyDrive:$DiskNum")
                if ($PartStyle -eq "GPT") { $vArgs += "/GPT" }
                if (-not $UseSB) { $vArgs += "/NoSB" }
                $vArgs += "/FS:$FsType"
                $p = Start-Process -FilePath $VentoyExe -ArgumentList $vArgs -WorkingDirectory (Split-Path $VentoyExe) -Wait -PassThru -WindowStyle Hidden
                if ($p.ExitCode -ne 0) { throw "Ventoy2Disk.exe failed (code $($p.ExitCode))" }
                Start-Sleep -Seconds 3
            }

            $Sync.Status = "Updating VTOYEFI bootloader and MOK key..."
            $Sync.Progress = 50
            Update-HostStorageCache
            $efiL = Get-FreeLetter
            try {
                Mount-Part $DiskNum 2 $efiL
                $efiDir = "${efiL}:\EFI\BOOT"
                if (-not (Test-Path $efiDir)) { New-Item -ItemType Directory -Path $efiDir -Force | Out-Null }
                $srcEfi = Join-Path $PayloadEfi "grubx64_real.efi"
                $dstEfi = Join-Path $efiDir "grubx64_real.efi"
                Copy-Item $srcEfi $dstEfi -Force
                Copy-Item (Join-Path $PayloadEfi "ENROLL_THIS_KEY_IN_MOKMANAGER.cer") "${efiL}:\ENROLL_THIS_KEY_IN_MOKMANAGER.cer" -Force
                if ((Get-FileHash $srcEfi -Algorithm SHA256).Hash -ne (Get-FileHash $dstEfi -Algorithm SHA256).Hash) {
                    throw "SHA-256 mismatch on grubx64_real.efi"
                }
            } finally {
                Unmount-Part $DiskNum 2 $efiL
            }

            $Sync.Status = "Deploying theme, icons, wallpapers and custom style..."
            $Sync.Progress = 75
            $part1 = Get-Partition -DiskNumber $DiskNum -PartitionNumber 1
            $dL = $part1.DriveLetter
            $dTemp = $false
            if (-not $dL) { $dL = Get-FreeLetter; Mount-Part $DiskNum 1 $dL; $dTemp = $true }
            try {
                $dRoot = "${dL}:"
                $vDst = Join-Path $dRoot "ventoy"
                $tDst = Join-Path $vDst "theme\grubui_boots"
                New-Item -ItemType Directory -Path $tDst -Force | Out-Null
                Copy-Item (Join-Path $PayloadVentoy "theme\grubui_boots\*") $tDst -Recurse -Force
                Copy-Item (Join-Path $PayloadVentoy "ventoy.json") (Join-Path $vDst "ventoy.json") -Force
                Copy-Item (Join-Path $PayloadVentoy "ventoy_wimboot.img") (Join-Path $vDst "ventoy_wimboot.img") -Force
                Copy-Item (Join-Path $PayloadVentoy "ventoy_vhdboot.img") (Join-Path $vDst "ventoy_vhdboot.img") -Force
                Copy-Item (Join-Path $PayloadRoot "autorun.ico") (Join-Path $dRoot "autorun.ico") -Force
                Copy-Item (Join-Path $PayloadRoot "autorun.inf") (Join-Path $dRoot "autorun.inf") -Force

                # Apply Visual Studio customizations
                $confContent = @"
[general]
title_text = $($CustomCfg.TitleText)
show_footer_hints = 1
show_menu_tips = 1
show_timeout = 1

[colors]
accent_color = $($CustomCfg.AccentHex)
selection_color = $($CustomCfg.SelHex)
selection_border_color = $($CustomCfg.SelBorderHex)
title_color = #F8FAFC
item_color = #94A3B8
selected_item_color = #FFFFFF
tip_color = #E2E8F0
card_bg_color = #09101E
card_bg_alpha = $($CustomCfg.AlphaVal)
card_border_radius = 14
background_color = #050A14

[preview_card]
enabled = 1
show_title = 1
max_title_chars = 16
icon_size = 128
card_width = 248
card_height = 216

[diagonal_wallpaper]
enabled = $($CustomCfg.DiagEn)
line_color = $($CustomCfg.AccentHex)
line_width = 3
line_glow = 1
vignette_strength = 35
cache_slots = 6
default_wallpaper = default.jpg

[stickman]
enabled = $($CustomCfg.StickEn)
fps = 60
speed_percent = $($CustomCfg.SpeedPct)
body_color = $($CustomCfg.BodyHex)
head_color = $($CustomCfg.BodyHex)
scarf_color = $($CustomCfg.ScarfHex)
saber_core_color = #E0F2FE
saber_glow_color = $($CustomCfg.SaberHex)
beam_color = $($CustomCfg.BeamHex)
spark_color = $($CustomCfg.SparkHex)
"@
                Set-Content -Path (Join-Path $tDst "grubui.conf") -Value $confContent -Encoding UTF8

                $ttPath = Join-Path $tDst "theme.txt"
                if (Test-Path $ttPath) {
                    $tt = Get-Content $ttPath -Raw -Encoding UTF8
                    $tt = $tt -replace 'text = "GrubUi"', ('text = "' + $CustomCfg.TitleText + '"')
                    if ($CustomCfg.AccentHex.ToUpper() -ne "#38BDF8") {
                        $tt = $tt.Replace("#38BDF8", $CustomCfg.AccentHex)
                    }
                    Set-Content -Path $ttPath -Value $tt -Encoding UTF8
                }

                if ($CustomCfg.CustomWp -and (Test-Path $CustomCfg.CustomWp)) {
                    Convert-Wallpaper1080p $CustomCfg.CustomWp (Join-Path $tDst "background.png")
                }
                if ($CustomCfg.SelHex.ToUpper() -ne "#2563EB") {
                    Get-ChildItem $tDst -Filter "selected_item_*.png" | ForEach-Object { Recolor-Png $_.FullName $CustomCfg.SelHex }
                }
                if ($CustomCfg.AccentHex.ToUpper() -ne "#38BDF8") {
                    Get-ChildItem $tDst -Filter "menu_*.png" | ForEach-Object { Recolor-Png $_.FullName $CustomCfg.AccentHex }
                    Get-ChildItem $tDst -Filter "slider_*.png" | ForEach-Object { Recolor-Png $_.FullName $CustomCfg.AccentHex }
                }
                foreach ($kv in $CustomCfg.CustomIcons.GetEnumerator()) {
                    if (Test-Path $kv.Value) {
                        New-Item -ItemType Directory -Path (Join-Path $tDst "icons") -Force | Out-Null
                        New-Item -ItemType Directory -Path (Join-Path $tDst "icons_big") -Force | Out-Null
                        Convert-IconPngs $kv.Value (Join-Path $tDst "icons\$($kv.Key).png") (Join-Path $tDst "icons_big\$($kv.Key).png")
                    }
                }
                foreach ($kv in $CustomCfg.CustomWps.GetEnumerator()) {
                    if (Test-Path $kv.Value) {
                        New-Item -ItemType Directory -Path (Join-Path $tDst "wallpapers") -Force | Out-Null
                        Convert-DiagonalWallpaperJpg $kv.Value (Join-Path $tDst "wallpapers\$($kv.Key).jpg")
                    }
                }
                $vJsonSrc = Join-Path $PayloadVentoy "ventoy.json"
                if ($CustomCfg.AddedClasses.Count -gt 0 -or $CustomCfg.AddedAliases.Count -gt 0 -or $CustomCfg.AddedTips.Count -gt 0) {
                    $vjObj = Get-Content $vJsonSrc -Raw -Encoding UTF8 | ConvertFrom-Json
                    $newMc = New-Object System.Collections.ArrayList
                    foreach ($r in $CustomCfg.AddedClasses) {
                        if ($r.dir) { $newMc.Add([PSCustomObject]@{ dir = $r.dir; class = $r.class }) | Out-Null }
                        else { $newMc.Add([PSCustomObject]@{ key = $r.key; class = $r.class }) | Out-Null }
                    }
                    foreach ($r in $vjObj.menu_class) { $newMc.Add($r) | Out-Null }
                    $vjObj.menu_class = $newMc.ToArray()

                    $newMa = New-Object System.Collections.ArrayList
                    foreach ($a in $CustomCfg.AddedAliases) { $newMa.Add([PSCustomObject]@{ dir = $a.dir; alias = $a.alias }) | Out-Null }
                    foreach ($a in $vjObj.menu_alias) { $newMa.Add($a) | Out-Null }
                    $vjObj.menu_alias = $newMa.ToArray()

                    $newMt = New-Object System.Collections.ArrayList
                    foreach ($t in $CustomCfg.AddedTips) { $newMt.Add([PSCustomObject]@{ dir = $t.dir; tip = $t.tip }) | Out-Null }
                    if ($vjObj.menu_tip -and $vjObj.menu_tip.tips) {
                        foreach ($t in $vjObj.menu_tip.tips) { $newMt.Add($t) | Out-Null }
                        $vjObj.menu_tip.tips = $newMt.ToArray()
                    }

                    $tmpVj = Join-Path $env:TEMP "grubui_ventoy_custom.json"
                    [System.IO.File]::WriteAllText($tmpVj, ($vjObj | ConvertTo-Json -Depth 10), (New-Object System.Text.UTF8Encoding $false))
                    Copy-Item $tmpVj (Join-Path $vDst "ventoy.json") -Force
                    $vJsonSrc = $tmpVj
                }
                foreach ($kv in $CustomCfg.HiddenFolders.GetEnumerator()) {
                    $rel = ($kv.Key.TrimStart("/")).Replace("/", "\")
                    if ($rel) {
                        $targetDir = Join-Path $dRoot $rel
                        $ignFile = Join-Path $targetDir ".ventoyignore"
                        if ($kv.Value) {
                            New-Item -ItemType Directory -Path $targetDir -Force | Out-Null
                            if (-not (Test-Path $ignFile)) { New-Item -ItemType File -Path $ignFile -Force | Out-Null }
                        } else {
                            if (Test-Path $ignFile) { Remove-Item $ignFile -Force }
                        }
                    }
                }

                foreach ($sub in @("Linux", "Windows", "WinPE_Rescue", "Boot_Tools")) {
                    New-Item -ItemType Directory -Path (Join-Path $dRoot "OSimages\$sub") -Force | Out-Null
                }
                if ((Get-FileHash $vJsonSrc -Algorithm SHA256).Hash -ne (Get-FileHash (Join-Path $vDst "ventoy.json") -Algorithm SHA256).Hash) {
                    throw "SHA-256 mismatch on ventoy.json"
                }
                try { Set-Volume -DriveLetter $dL -NewFileSystemLabel "GrubUiBoots" -ErrorAction SilentlyContinue | Out-Null } catch {}
            } finally {
                if ($dTemp) { Unmount-Part $DiskNum 1 $dL }
            }

            $Sync.Progress = 100
            $Sync.Status = "Completed! SHA-256 verified and USB ready."
        } catch {
            $Sync.Error = $_.Exception.Message
        } finally {
            $Sync.Done = $true
        }
    }).AddArgument($BaseDir).AddArgument([int]$d.Number).AddArgument($Mode).AddArgument($partStyle).AddArgument($fsType).AddArgument($useSB).AddArgument($customCfg).AddArgument($script:SyncState) | Out-Null

    $async = $ps.BeginInvoke()
    $timer = New-Object System.Windows.Threading.DispatcherTimer
    $timer.Interval = [TimeSpan]::FromMilliseconds(150)
    $timer.Add_Tick({
        $PrgBar.Value = $script:SyncState.Progress
        $TxtStatus.Text = $script:SyncState.Status
        if ($script:SyncState.Done) {
            $timer.Stop()
            $ps.EndInvoke($async) | Out-Null
            $ps.Dispose()
            $BtnInstall.IsEnabled = $true
            $BtnUpdate.IsEnabled = $true
            $BtnRefresh.IsEnabled = $true
            if ($script:SyncState.Error) {
                $PrgBar.Value = 0
                $TxtStatus.Text = "Error: $($script:SyncState.Error)"
                [System.Windows.MessageBox]::Show($script:SyncState.Error, "Installation Error", "OK", "Error") | Out-Null
            } else {
                [System.Windows.MessageBox]::Show("GrubUi-Boots installed/updated successfully!", "Success", "OK", "Information") | Out-Null
            }
            Refresh-UsbList
        }
    })
    $timer.Start()
}

$BtnInstall.Add_Click({ Start-Worker "fresh" })
$BtnUpdate.Add_Click({ Start-Worker "update" })

Refresh-UsbList
$Window.ShowDialog() | Out-Null
