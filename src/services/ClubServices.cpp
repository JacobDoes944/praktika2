#include "services/ClubServices.h"
#include "data/Repositories.h"
#include "domain/Accounts.h"
#include "domain/Core.h"
#include "services/AccountServices.h"
#include "domain/Memberships.h"


MemberService::MemberService(IMemberRepository& members, ISubscriptionRepository& subscriptions,
                             IUserRepository& users, AuditService& audit)
    : m_members(members)
    , m_subscriptions(subscriptions)
    , m_users(users)
    , m_audit(audit)
{
}

std::vector<std::shared_ptr<Member>> MemberService::list(const UserAccount& actor) const
{
    actor.requirePermission(Permission::ViewMembers);
    return m_members.findAll();
}

std::vector<std::shared_ptr<Member>> MemberService::search(const UserAccount& actor, const QString& text) const
{
    actor.requirePermission(Permission::ViewMembers);
    return text.trimmed().isEmpty() ? m_members.findAll() : m_members.search(text);
}

std::shared_ptr<Member> MemberService::getById(const UserAccount& actor, int memberId) const
{
    actor.requirePermission(Permission::ViewMembers);
    auto member = m_members.findById(memberId);
    if (!member)
        throw NotFoundException(QStringLiteral("Narys nerastas."));
    return member;
}

void MemberService::ensureEmailFree(const QString& email, int ownMemberId) const
{
    auto other = m_members.findByEmail(email);
    if (other && other->id() != ownMemberId)
        throw ValidationException(QStringLiteral("Toks el. paštas jau užregistruotas."));
}

int MemberService::create(const UserAccount& actor, const Member& member)
{
    actor.requirePermission(Permission::ManageMembers);
    ensureEmailFree(member.email(), 0);
    const int id = m_members.add(member);
    m_audit.record(&actor, QStringLiteral("CREATE_MEMBER"), QStringLiteral("Member"), id, member.fullName());
    return id;
}

void MemberService::update(const UserAccount& actor, const Member& member)
{
    actor.requirePermission(Permission::ManageMembers);
    if (!m_members.findById(member.id()))
        throw NotFoundException(QStringLiteral("Narys nerastas."));
    ensureEmailFree(member.email(), member.id());
    m_members.update(member);
    m_audit.record(&actor, QStringLiteral("UPDATE_MEMBER"), QStringLiteral("Member"), member.id(),
                   QStringLiteral("%1, statusas: %2, pažyma iki: %3")
                       .arg(member.fullName(), displayName(member.status()),
                            member.hasHealthCert() ? member.healthCertValidUntil().toString(Qt::ISODate)
                                                   : QStringLiteral("—")));
}

void MemberService::remove(const UserAccount& actor, int memberId)
{
    actor.requirePermission(Permission::ManageMembers);
    if (m_subscriptions.hasAnyForMember(memberId))
        throw BusinessRuleException(QStringLiteral(
            "Narys turi narysčių istoriją, todėl jo ištrinti negalima. Pakeiskite statusą į „Užblokuotas“."));
    if (m_users.findByMemberId(memberId))
        throw BusinessRuleException(QStringLiteral(
            "Narys turi prisijungimo paskyrą. Pirmiausia ją turi ištrinti administratorius."));
    m_members.remove(memberId);
    m_audit.record(&actor, QStringLiteral("DELETE_MEMBER"), QStringLiteral("Member"), memberId);
}

std::shared_ptr<Member> MemberService::myProfile(const UserAccount& actor) const
{
    actor.requirePermission(Permission::EditOwnProfile);
    auto member = m_members.findById(actor.linkedMemberId());
    if (!member)
        throw NotFoundException(QStringLiteral("Jūsų nario duomenys nerasti."));
    return member;
}

void MemberService::updateOwnProfile(const UserAccount& actor, const QString& email, const QString& phone)
{
    auto member = myProfile(actor);
    member->setEmail(email);
    member->setPhone(phone);
    ensureEmailFree(member->email(), member->id());
    m_members.update(*member);
    m_audit.record(&actor, QStringLiteral("UPDATE_OWN_PROFILE"), QStringLiteral("Member"), member->id());
}

MembershipPlanService::MembershipPlanService(IMembershipPlanRepository& plans, AuditService& audit)
    : m_plans(plans)
    , m_audit(audit)
{
}

std::vector<std::shared_ptr<Membership>> MembershipPlanService::listAll() const
{
    return m_plans.findAll();
}

std::vector<std::shared_ptr<Membership>> MembershipPlanService::listActive() const
{
    return m_plans.findActive();
}

std::shared_ptr<Membership> MembershipPlanService::getById(int planId) const
{
    auto plan = m_plans.findById(planId);
    if (!plan)
        throw NotFoundException(QStringLiteral("Narystės planas nerastas."));
    return plan;
}

int MembershipPlanService::create(const UserAccount& actor, const QString& typeName, const QString& name,
                                  const Money& basePrice, const QString& description)
{
    actor.requirePermission(Permission::ManagePlans);
    auto plan = MembershipFactory::create(typeName, 0, name, basePrice, description, true);
    const int id = m_plans.add(*plan);
    m_audit.record(&actor, QStringLiteral("CREATE_PLAN"), QStringLiteral("MembershipPlan"), id,
                   QStringLiteral("%1 (%2), %3").arg(plan->name(), plan->typeDisplayName(), basePrice.toString()));
    return id;
}

void MembershipPlanService::update(const UserAccount& actor, int planId, const QString& name,
                                   const QString& description, bool isActive)
{
    actor.requirePermission(Permission::ManagePlans);
    auto plan = getById(planId);
    plan->setName(name);
    plan->setDescription(description);
    plan->setActive(isActive);
    m_plans.update(*plan);
    m_audit.record(&actor, QStringLiteral("UPDATE_PLAN"), QStringLiteral("MembershipPlan"), planId, plan->name());
}

void MembershipPlanService::changePrice(const UserAccount& actor, int planId, const Money& newPrice)
{
    actor.requirePermission(Permission::EditPlanPrices);
    auto plan = getById(planId);
    const Money oldPrice = plan->basePrice();
    plan->setBasePrice(newPrice);
    m_plans.update(*plan);
    m_audit.record(&actor, QStringLiteral("CHANGE_PLAN_PRICE"), QStringLiteral("MembershipPlan"), planId,
                   QStringLiteral("%1: %2 -> %3").arg(plan->name(), oldPrice.toString(), newPrice.toString()));
}

void MembershipPlanService::remove(const UserAccount& actor, int planId)
{
    actor.requirePermission(Permission::ManagePlans);
    m_plans.remove(planId);
    m_audit.record(&actor, QStringLiteral("DELETE_PLAN"), QStringLiteral("MembershipPlan"), planId);
}

ServiceCatalogService::ServiceCatalogService(IServiceRepository& services, AuditService& audit)
    : m_services(services)
    , m_audit(audit)
{
}

std::vector<std::shared_ptr<Service>> ServiceCatalogService::listAll() const
{
    return m_services.findAll();
}

std::vector<std::shared_ptr<Service>> ServiceCatalogService::listActive() const
{
    return m_services.findActive();
}

std::shared_ptr<Service> ServiceCatalogService::getById(int serviceId) const
{
    auto service = m_services.findById(serviceId);
    if (!service)
        throw NotFoundException(QStringLiteral("Paslauga nerasta."));
    return service;
}

int ServiceCatalogService::create(const UserAccount& actor, const QString& name, const QString& description,
                                  const Money& pricePerDay)
{
    actor.requirePermission(Permission::ManageServices);
    const Service service(0, name, pricePerDay, description, true);
    const int id = m_services.add(service);
    m_audit.record(&actor, QStringLiteral("CREATE_SERVICE"), QStringLiteral("Service"), id, service.name());
    return id;
}

void ServiceCatalogService::updateInfo(const UserAccount& actor, int serviceId, const QString& name,
                                       const QString& description, bool isActive)
{
    actor.requirePermission(Permission::ManageServices);
    auto service = getById(serviceId);
    service->setName(name);
    service->setDescription(description);
    service->setActive(isActive);
    m_services.update(*service);
    m_audit.record(&actor, QStringLiteral("UPDATE_SERVICE"), QStringLiteral("Service"), serviceId, service->name());
}

void ServiceCatalogService::changePrice(const UserAccount& actor, int serviceId, const Money& newPrice)
{
    actor.requirePermission(Permission::EditServicePrices);
    auto service = getById(serviceId);
    const Money oldPrice = service->pricePerDay();
    service->setPricePerDay(newPrice);
    m_services.update(*service);
    m_audit.record(&actor, QStringLiteral("CHANGE_SERVICE_PRICE"), QStringLiteral("Service"), serviceId,
                   QStringLiteral("%1: %2 -> %3").arg(service->name(), oldPrice.toString(), newPrice.toString()));
}

void ServiceCatalogService::remove(const UserAccount& actor, int serviceId)
{
    actor.requirePermission(Permission::ManageServices);
    m_services.remove(serviceId);
    m_audit.record(&actor, QStringLiteral("DELETE_SERVICE"), QStringLiteral("Service"), serviceId);
}
