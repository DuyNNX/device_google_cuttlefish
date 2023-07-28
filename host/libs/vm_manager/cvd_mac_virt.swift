import Foundation
import Virtualization

func repeatedFlag(_ name: String) -> [String] {
    CommandLine.arguments.filter { $0.contains("-" + name + "=") }
        .map { String($0[($0.index(after: $0.firstIndex(of: "=")!))...]) }
}

func flag(_ name: String) -> String? {
    let repeated = repeatedFlag(name)
    switch repeated.count {
        case 1: return repeated[0]
        default: return Optional.none
    }
}

let configuration = VZVirtualMachineConfiguration()
configuration.cpuCount = Int(flag("cpus")!)!
configuration.memorySize = UInt64(flag("memory_mb")!)! * 1024 * 1024

let kernel = URL(fileURLWithPath: flag("kernel")!, isDirectory: false)
let bootLoader = VZLinuxBootLoader(kernelURL: kernel)
let initialRamdisk = URL(fileURLWithPath: flag("ramdisk")!, isDirectory: false)
bootLoader.initialRamdiskURL = initialRamdisk
bootLoader.commandLine = flag("kernel_cmdline")!
configuration.bootLoader = bootLoader

configuration.storageDevices = repeatedFlag("disk")
    .map {
        let url = URL(fileURLWithPath: $0)
        let attachment = try! VZDiskImageStorageDeviceAttachment(url: url, readOnly: false)
        return VZVirtioBlockDeviceConfiguration(attachment: attachment)
    }

configuration.networkDevices = (0...2).map { _ in
    let netConfig = VZVirtioNetworkDeviceConfiguration()
    netConfig.attachment = VZNATNetworkDeviceAttachment()
    return netConfig
}

func console(_ flagValue: String) -> VZFileHandleSerialPortAttachment {
    if flagValue == "stdout" {
        return VZFileHandleSerialPortAttachment(
            fileHandleForReading: FileHandle.standardInput,
            fileHandleForWriting: FileHandle.standardOutput);
    } else if flagValue == "stderr" {
        return VZFileHandleSerialPortAttachment(
            fileHandleForReading: Optional.none,
            fileHandleForWriting: FileHandle.standardError);
    }
    let channels = flagValue.split(separator: ",")
    switch channels.count {
        case 0:
            return VZFileHandleSerialPortAttachment(
                fileHandleForReading: Optional.none,
                fileHandleForWriting: Optional.none)
        case 1:
            let write = URL(fileURLWithPath: String(channels[0]))
            return VZFileHandleSerialPortAttachment(
                fileHandleForReading: Optional.none,
                fileHandleForWriting: try! FileHandle(forWritingTo: write))
        case 2:
            let write = URL(fileURLWithPath: String(channels[0]))
            let read = URL(fileURLWithPath: String(channels[1]))
            return VZFileHandleSerialPortAttachment(
                fileHandleForReading: try! FileHandle(forReadingFrom: read),
                fileHandleForWriting: try! FileHandle(forWritingTo: write))
        default: fatalError("Bad value")
    }
}

configuration.serialPorts = repeatedFlag("serial")
    .map {
        let config = VZVirtioConsoleDeviceSerialPortConfiguration()
        config.attachment = console($0)
        return config
    }

configuration.consoleDevices = repeatedFlag("console")
    .map {
        let config = VZVirtioConsoleDeviceConfiguration()
        config.ports.maximumPortCount = 1
        let port = VZVirtioConsolePortConfiguration()
        port.attachment = console($0)
        port.isConsole = true
        config.ports[0] = port
        return config
    }

let graphics = VZVirtioGraphicsDeviceConfiguration()
graphics.scanouts = repeatedFlag("display")
    .map {
        let dimensions = $0.split(separator: ",")
        guard dimensions.count == 2 else { fatalError("bad -display") }
        return VZVirtioGraphicsScanoutConfiguration(
            widthInPixels: Int(dimensions[0])!,
            heightInPixels: Int(dimensions[1])!)
    }
if graphics.scanouts.count > 0 {
    configuration.graphicsDevices = [graphics]
}

try! configuration.validate()

let virtualMachine = VZVirtualMachine(configuration: configuration)

let delegate = Delegate()
virtualMachine.delegate = delegate

virtualMachine.start { (result) in
    if case let .failure(error) = result {
        print("Failed to start the virtual machine. \(error)")
        exit(EXIT_FAILURE)
    }
}

print("Starting VM")

RunLoop.main.run(until: Date.distantFuture)

// MARK: - Virtual Machine Delegate

class Delegate: NSObject {
}

extension Delegate: VZVirtualMachineDelegate {
    func guestDidStop(_ virtualMachine: VZVirtualMachine) {
        print("The guest shut down. Exiting.")
        exit(EXIT_SUCCESS)
    }
}
